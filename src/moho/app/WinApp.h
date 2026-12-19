// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. Source-available; see LICENSE.
#pragma once

#include "platform/PlatformDefines.h"

#include <cstddef>
#include <cstdint>
#include <string>

#include "scfa/core/containers/String.h"
#include "moho/task/CTaskThread.h"

struct _EXCEPTION_POINTERS;
class ShellWindow;
class ShellString;

namespace moho
{
  class CWaitHandleSet;
  class IWinApp;

  struct SPlatSymbolInfo
  {
    std::uintptr_t addr;
    fa::string symbol;
    std::uintptr_t symDis;
    fa::string filename;
    std::uint32_t lineNum;
    std::uint32_t lineDis;

    /**
     * Formats one resolved symbol line as:
     * `symbol + symDis bytes (file(lineNum) + lineDis bytes)`.
     */
    [[nodiscard]] fa::string FormatResolvedLine() const;
  };

#if SCFA_PLATFORM_WINDOWS && SCFA_ARCH_64BIT
#else
#endif

  /**
   * Returns the task stage run before each frame's window events.
   */
  CTaskStage& WIN_GetBeforeEventsStage();

  /**
   * Returns the task stage run before each frame's idle wait.
   */
  CTaskStage& WIN_GetBeforeWaitStage();

  /**
   * Returns one process-lifetime wait-handle set singleton used by the main
   * message/event wait lanes.
   */
  CWaitHandleSet* WIN_GetWaitHandleSet();

  /**
   * Drives app bootstrap, frame pumping, and shutdown around the IWinApp interface.
   */
  void WIN_AppExecute(IWinApp* app);

  /**
   * Schedules wakeup deadline in absolute milliseconds since `wakeupTimer`
   * baseline; keeps the earliest pending deadline and uses zero for immediate wake.
   */
  void WIN_SetWakeupTimer(float milliseconds);

  /**
   * Requests immediate exit from the active wx app main loop.
   */
  void WIN_AppRequestExit();

  /**
   * Updates the process-global main-window owner pointer.
   */
  void WIN_SetMainWindow(ShellWindow* mainWindow);

  /**
   * Initializes symbol-handler state and process-wide platform mutex. Uses DbgHelp options:
   * `SYMOPT_FAIL_CRITICAL_ERRORS | SYMOPT_LOAD_LINES | SYMOPT_DEFERRED_LOADS | SYMOPT_UNDNAME` (`0x216`).
   */
  void PLAT_Init();

  /**
   * Installs the engine top-level SEH filter.
   */
  void PLAT_CatchStructuredExceptions();

  /**
   * Tears down symbol-handler state initialized by `PLAT_Init`.
   */
  void PLAT_Exit();

  /**
   * Sets the directory root used for crash-report attachments and normalizes
   * a trailing path separator.
   */
  void PLAT_InitErrorReportOutputDir(const wchar_t* outputDir);

  /**
   * Adds one wide-path attachment to the crash-report file list when it is
   * non-empty and not already present.
   */
  void PLAT_RegisterFileForErrorReport(const wchar_t* file);

  /**
   * Added in our engine implementation (dedicated-server plan WPL.4): the crash-report output directory
   * PLAT_InitErrorReportOutputDir set (with its trailing `\`), for the client's crash-report writers.
   */
  std::wstring PLAT_GetErrorReportOutputDir();

  /**
   * Persists recent in-memory log lines into a `.sclog` file under the current
   * report directory and registers that file for crash attachments.
   */
  void PLAT_CreateGameLogForReport();

  /**
   * Returns UTF-8 text containing recent log-history lines for crash/report
   * output flows.
   */
  fa::string LOG_GetRecentLines(std::uint32_t maxLines);

  /**
   * Captures up to `maxFrames` return addresses from the supplied CPU context
   * (or current thread context when null).
   */
  std::uint32_t PLAT_GetCallStack(void* contextRecord, std::uint32_t maxFrames, std::uintptr_t* outFrames);

  /**
   * Resolves one callstack address into symbol/file/line metadata when available.
   */
  bool PLAT_GetSymbolInfo(std::uintptr_t address, SPlatSymbolInfo* outInfo);

  /**
   * Formats callstack entries from `[firstFrame, endFrame)` into text lines.
   */
  fa::string PLAT_FormatCallstack(std::int32_t firstFrame, std::int32_t endFrame, const std::uintptr_t* frames);

  /**
   * Reads one registry value payload into `outData` and returns byte count read.
   * The read size is clamped to 0x100 bytes.
   */
  std::uint32_t PLAT_GetRegistryValue(const char* keyPath, void* outData, std::uint32_t maxDataBytes);

  /**
   * Returns the clipboard's text in UTF-8, empty when it holds none, through the
   * window system (issue #409).
   */
  fa::string WIN_GetClipboardText();

  /**
   * Displays a UTF-8 message box using the active engine main window as owner
   * when available.
   */
  void WIN_OkBox(scfa::StrArg caption, scfa::StrArg text);

  /**
   * Added in our engine implementation (dedicated-server plan WPL.4, WPR.12):
   * shows WIN_OkBox's box (moho/misc/WinPlatform.cpp). A program without the
   * client (headless, the game server) has no window to show it in: WIN_OkBox
   * then writes the text to stderr.
   */
  using OkBoxPresenterHook = void (*)(scfa::StrArg caption, scfa::StrArg text);
  extern OkBoxPresenterHook sOkBoxPresenter;

  /**
   * Added in our engine implementation (dedicated-server plan WPL.4): ends the
   * client's main loop (`TheApp->ExitMainLoop()` when there is an application
   * object), for simulation-side callers such as the core Lua set's
   * EndLoggingStats. WinApp.cpp sets it during static initialisation; defined
   * in moho/misc/WinPlatform.cpp. Without a client it is null and nothing
   * exits.
   */
  using AppExitMainLoopHook = void (*)();
  extern AppExitMainLoopHook sAppExitMainLoop;

  /**
   * Added in our engine implementation (dedicated-server plan WPL.4):
   * dispatches the client's pending window events, then runs idle processing
   * until it asks for no more (TheApp's Pending/Dispatch/ProcessIdle), for
   * CSimDriver::PerformNextEvent. WinApp.cpp sets it during static
   * initialisation; defined in moho/misc/WinPlatform.cpp. Without a client it
   * is null and there is nothing to pump.
   */
  using AppPumpEventsHook = void (*)();
  extern AppPumpEventsHook sAppPumpEvents;

  /**
   * Added in our engine implementation (dedicated-server plan WPL.4): one step of
   * the event pump a Lua thread paused in the script debugger runs
   * (PausedMainThread): when the client's application object has a pending event,
   * dispatches it and returns true; otherwise, when `processIdle` is set, runs
   * idle processing and stores whether it asks for more, and returns false.
   * WinApp.cpp sets it during static initialisation; defined in
   * moho/misc/WinPlatform.cpp.
   */
  using AppPumpStepHook = bool (*)(bool& processIdle);
  extern AppPumpStepHook sAppPumpStep;

  /**
   * Converts current `GetLastError()` value into readable UTF-8 text.
   */
  fa::string WIN_GetLastError();

  /**
   * Puts the text on the clipboard through the window system (issue #409).
   */
  bool WIN_CopyToClipboard(const wchar_t* text);

  /**
   * Destroys all managed dialog/frame windows and unlinks their registry slots.
   */
  void WINX_Exit();

  /**
   * Loads splash image content and replaces the active splash-screen runtime.
   */
  void WINX_InitSplash(scfa::StrArg filename);

  /**
   * Ensures the log dialog window object exists before first use.
   */
  void WINX_PrecreateLogWindow();

  /**
   * Destroys and clears active splash-screen state.
   */
  void WINX_ExitSplash();

  /**
   * Restores the wakeup timer duration lane to the process-default infinity
   * value used at startup.
   */
  void register_wakeupTimer();

  /**
   * Re-initializes the shared wakeup timer baseline used by the main loop.
   */
  void register_startTime();

} // namespace moho
