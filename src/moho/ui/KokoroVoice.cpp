// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2026 Draiget and contributors. Source-available; see LICENSE.
#include "moho/ui/KokoroVoice.h"

#include <Windows.h>
#include <ShlObj.h>
#include <string>
#include <vector>

namespace
{
  struct Close
  {
    void operator()(
      HANDLE handle
    ) const
    {
      if (handle != INVALID_HANDLE_VALUE) {
        CloseHandle(handle);
      }
    }
  };
  using Handle = std::unique_ptr<void, Close>;

  const std::wstring& Home()
  {
    // The reader may still be starting its child while the UI thread tears down its statics.
    thread_local const auto path = [] {
      PWSTR local = nullptr;
      if (FAILED(SHGetKnownFolderPath(FOLDERID_LocalAppData, 0, nullptr, &local))) {
        return std::wstring{};
      }
      std::wstring folder(local);
      CoTaskMemFree(local);
      return folder + L"\\Microchip\\faf-kokoro\\";
    }();
    return path;
  }

  constexpr auto kPython = L"venv\\Scripts\\python.exe";
  constexpr auto kScript = L"worker.py";

  bool Pipe(
    Handle& read,
    Handle& write,
    bool parentReads
  )
  {
    SECURITY_ATTRIBUTES security{sizeof(security), nullptr, TRUE};
    HANDLE r, w;
    if (!CreatePipe(&r, &w, &security, 8192)) {
      return false;
    }
    read.reset(r);
    write.reset(w);
    return SetHandleInformation(parentReads ? r : w, HANDLE_FLAG_INHERIT, 0) != FALSE;
  }
} // namespace

namespace moho
{
  bool KokoroVoice::Installed()
  {
    if (Home().empty()) {
      return false;
    }
    for (const auto file : {kPython, kScript, L"kokoro-v1.0.onnx", L"voices-v1.0.bin"}) {
      const DWORD flags = GetFileAttributesW((Home() + file).c_str());
      if (flags == INVALID_FILE_ATTRIBUTES || (flags & FILE_ATTRIBUTE_DIRECTORY)) {
        return false;
      }
    }
    return true;
  }

  struct KokoroVoice::Process
  {
    Handle input, output, process, job;

    bool Start()
    {
      Handle childInput, childOutput;
      if (!Installed() || !Pipe(childInput, input, false) || !Pipe(output, childOutput, true)) {
        return false;
      }
      // The venv redirector may itself start Python. Cancel and process exit must also stop that child.
      job.reset(CreateJobObjectW(nullptr, nullptr));
      JOBOBJECT_EXTENDED_LIMIT_INFORMATION limits{};
      limits.BasicLimitInformation.LimitFlags = JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;
      if (!job || !SetInformationJobObject(job.get(), JobObjectExtendedLimitInformation, &limits, sizeof(limits))) {
        return false;
      }
      SECURITY_ATTRIBUTES security{sizeof(security), nullptr, TRUE};
      Handle errors(
        CreateFileW(L"NUL", GENERIC_WRITE, FILE_SHARE_WRITE | FILE_SHARE_READ, &security, OPEN_EXISTING, 0, nullptr)
      );
      if (errors.get() == INVALID_HANDLE_VALUE) {
        return false;
      }

      // Inherit only the three standard streams. Assign the job at creation so there is no unowned process.
      STARTUPINFOEXW start{};
      start.StartupInfo.cb = sizeof(start);
      start.StartupInfo.dwFlags = STARTF_USESTDHANDLES;
      start.StartupInfo.hStdInput = childInput.get();
      start.StartupInfo.hStdOutput = childOutput.get();
      start.StartupInfo.hStdError = errors.get();
      SIZE_T size = 0;
      InitializeProcThreadAttributeList(nullptr, 2, 0, &size);
      std::vector<unsigned char> data(size);
      start.lpAttributeList = reinterpret_cast<LPPROC_THREAD_ATTRIBUTE_LIST>(data.data());
      const auto exe = Home() + kPython;
      std::wstring command = L"\"" + exe + L"\" -I -u \"" + Home() + kScript + L"\"";
      if (!InitializeProcThreadAttributeList(start.lpAttributeList, 2, 0, &size)) {
        return false;
      }
      HANDLE inherit[]{childInput.get(), childOutput.get(), errors.get()};
      HANDLE jobs[]{job.get()};
      PROCESS_INFORMATION info{};
      const bool ok =
        UpdateProcThreadAttribute(
          start.lpAttributeList, 0, PROC_THREAD_ATTRIBUTE_HANDLE_LIST, inherit, sizeof(inherit), nullptr, nullptr
        ) &&
        UpdateProcThreadAttribute(
          start.lpAttributeList, 0, PROC_THREAD_ATTRIBUTE_JOB_LIST, jobs, sizeof(jobs), nullptr, nullptr
        ) &&
        CreateProcessW(
          exe.c_str(),
          command.data(),
          nullptr,
          nullptr,
          TRUE,
          CREATE_NO_WINDOW | EXTENDED_STARTUPINFO_PRESENT,
          nullptr,
          Home().c_str(),
          &start.StartupInfo,
          &info
        );
      DeleteProcThreadAttributeList(start.lpAttributeList);
      if (ok) {
        process.reset(info.hProcess);
        CloseHandle(info.hThread);
      }
      return ok;
    }

    bool ReadAloud(
      std::string_view text,
      int voice,
      int volume,
      int rate,
      std::stop_token stop
    )
    {
      // One request at a time, smaller than the empty pipe. Never put chat on the command line or in a file.
      const DWORD length = static_cast<DWORD>(text.size() + 3);
      std::string packet(reinterpret_cast<const char*>(&length), sizeof(length));
      packet.push_back(static_cast<char>(voice));
      packet.push_back(static_cast<char>(volume));
      packet.push_back(static_cast<char>(rate + 10));
      packet += text;
      DWORD count = 0;
      if (
        stop.stop_requested() ||
        !WriteFile(input.get(), packet.data(), static_cast<DWORD>(packet.size()), &count, nullptr) ||
        count != packet.size()
      ) {
        return false;
      }
      // Allow for model startup and at most 20 seconds of playback, even for pasted messages.
      const auto deadline = GetTickCount64() + 35000;
      while (!stop.stop_requested() && GetTickCount64() < deadline) {
        if (!PeekNamedPipe(output.get(), nullptr, 0, nullptr, &count, nullptr)) {
          break;
        }
        if (count) {
          char result = 0;
          return ReadFile(output.get(), &result, 1, &count, nullptr) && count == 1 && result == '1';
        }
        if (WaitForSingleObject(process.get(), 20) != WAIT_TIMEOUT) {
          break;
        }
      }
      return false;
    }
  };

  KokoroVoice::KokoroVoice() = default;
  KokoroVoice::~KokoroVoice() = default;

  bool KokoroVoice::Speak(
    std::string_view text,
    int voice,
    int volume,
    int rate,
    std::stop_token stop
  )
  {
    if (text.empty() || text.size() > 2048 || stop.stop_requested()) {
      return false;
    }
    if (!mProcess) {
      mProcess = std::make_unique<Process>();
      if (!mProcess->Start()) {
        mProcess.reset();
        return false;
      }
    }
    if (mProcess->ReadAloud(text, voice, volume, rate, stop)) {
      return true;
    }
    mProcess.reset();
    return false;
  }
} // namespace moho
