# Offline Kokoro voices for Chat Toaster

Use 64-bit Python 3.12 on Windows x64. From the repository root, run the following command in PowerShell.

```powershell
py -3.12 -I tools\kokoro-speech\install.py
```

The first install downloads Python wheels and the [Kokoro model and voices](https://github.com/thewh1teagle/kokoro-onnx/releases/tag/model-files-v1.0).
The runtime lives under `%LOCALAPPDATA%\Microchip\faf-kokoro`. Run the same command to update the worker or repair missing files. The installer checks both model files with SHA-256 and reuses verified copies.

Restart a compatible FAF-RE build. In Chat Toaster v15, press **Ctrl+Shift+M**, open **Speech**, select a Kokoro voice, enable reading and click **Save**. Windows desktop speech (SAPI) remains available as a fallback.

Speech runs locally in a separate process with two CPU threads. No chat is sent to a server. The first message loads the model. Following messages reuse it until you stop speech or exit the match.

To keep up with play, the reader queues up to three waiting messages. Kokoro reads up to 240 cleaned characters or 20 seconds per message. These limits affect only speech. The original chat and the simulation are unchanged.
