# Local Qwen3-TTS chat preview

This optional Windows tool reads short English messages using an authorised voice reference. It runs independently of FAF. No changes to the client, chat transport or simulation are required.

Use Python 3.12, an NVIDIA GPU with BF16 support, and a local copy of [Qwen3-TTS 12Hz 0.6B Base](https://huggingface.co/Qwen/Qwen3-TTS-12Hz-0.6B-Base) including its speech_tokenizer directory. The runner depends on the internal generation layout of qwen-tts 0.1.1 and Transformers 4.57.3. In an isolated environment, the tested installation commands are

```powershell
python -m pip install torch==2.6.0 torchaudio==2.6.0 --index-url https://download.pytorch.org/whl/cu124
python -m pip install qwen-tts==0.1.1 transformers==4.57.3 'numpy<2' 'setuptools<81'
```

For playback, put ffplay on PATH. For file output it is unnecessary. Run the following from this directory after replacing the paths with local ones. The reference transcript must match the words in the WAV.

```powershell
python preview.py --model C:\TTS\model --reference C:\TTS\voice.wav --transcript C:\TTS\words.txt
```

Type one message per line. The voice prompt, model weights and CUDA graph stay in memory until you exit with Ctrl+Z then Enter. To save a single preview, append `--output test.wav "Team, we need air support."` to the command. Use a new filename.

The Python API is `Voice(model_dir, reference_path, transcript_text).speak(text, emit)`. Keep the Voice instance alive between requests. The callback receives 24 kHz mono float32 arrays. Keep callbacks brief, as blocking playback delays the next chunk. The first audio measurement is the time until the first PCM block is ready, before any output-device buffering. Model startup is separate.

The runner is designed for one speaker and one message at a time. It caps generation at 384 frames (30.72 seconds) and uses a 768-position cache shared between prompt and output. Split long messages before synthesis. Audio is sampled and can vary between runs. Voice samples and model weights belong outside the repository.

Run `check_stream.py` with the same model, reference and transcript options to time chunks, check PCM levels and verify that replaying the same seed after a different message reproduces the original audio. This check does not use the audio device.

## DJ Voice Studio

Run `python studio.py --model "path/to/model"` with an optional text file as the last argument. Preview needs FFplay and export needs FFmpeg with Rubber Band and libmp3lame. Select **default** and add a local WAV with its transcript, or choose an expression to associate a recording with that voice. Paths and transcripts stay in the local user profile.

Select text and click an expression, or type tags such as `[warm]Welcome.[pause=0.5][excited]Ready?[reset]`. Each expression starts a new preset. Override it with `[pitch=+2]` (semitones), `[volume=-2]` (dB) or `[speed=1.2]`. Sliders apply across the script. Presets adjust delivery through audio processing and punctuation. The Base model never receives the tags. Recent phrases are cached in memory until eviction or exit.

## DJ Discord Mic (Windows)

Install the [VB-CABLE driver](https://vb-audio.com/Cable/) separately and configure a default reference named **DJ v2** in Studio. Run `python discord_mic.py --model "path/to/model"`. Keep headphones as the Windows and Discord playback device. Select **CABLE Output (VB-Audio Virtual Cable)** as the Discord input. The companion streams to **CABLE Input** and never falls back to speakers. Check Windows defaults after installing the driver.

Wait for Ready, then hide the window. Press Ctrl+Alt+D to open the dedicated text box over a windowed or borderless game. Enter speaks one message, Escape discards the draft and Ctrl+Alt+X stops speech. The shortcuts work globally while the companion runs. For normal in-match chat with the updated Windows client and microchipChatToaster v23, press Ctrl+Shift+M, open Speech, enable **Speak my public and team chat through DJ Discord Mic**, and Save. This is off by default. Everyone in your voice channel can hear team messages. Private, incoming, dictated and replay messages are excluded. Up to four messages can wait while speech is playing. Ctrl+Alt+X clears the queue. The companion does not mix your physical mic or control Discord. Use Discord voice activity or hold your push-to-talk key during playback. Quit to release the GPU.

## DJ Type to Talk and local playback

Run `python dj_type.py --model "path/to/model"` to type directly into a persistent desktop window without FAF or the overlay. Enter speaks or queues the message, Shift+Enter inserts a line break and Escape stops playback and clears queued messages. The app uses the same DJ v2 profile and VB-CABLE setup. Each running app loads its own copy of the voice model.

Select **Hear my voice on this PC** for messages typed in either desktop window. For game chat, use microchipChatToaster v24 with DJ Discord Mic running. Under **Speech**, enable outgoing Discord chat and **Hear my Discord speech on this PC**, then Save. Local playback starts off and uses the Windows default playback device. Keep speakers or headphones selected as the default. Both outputs receive the same generated speech. Device buffering can introduce a small timing difference.

### Optional speech correction

Choose **Editing** in DJ Type to Talk or DJ Discord Mic. In the companion this covers the overlay and game chat. Each app starts with editing off. Settings are captured on queueing and only affect speech.

- **Off** reads the original. **Basic** uses Windows spelling and local rules.
- **AI Grammar** corrects the draft. **AI Natural** aims for conversational speech. **AI Professional** requests a formal rewrite. Australian English is selected by default for AI modes. Clear it for US spelling.
- Enable **Preview before speaking** to edit the result and press Ctrl+Enter, use the original or press Escape to skip. Otherwise playback is automatic.

AI can change meaning. Preview important calls and unfamiliar names. Checks on numbers, mentions, common FAF terms and negation catch some errors. Rejected, unavailable or slow edits fall back to Basic after at most a nominal 6 seconds for short messages or 15 seconds for longer ones. Long scripts can exceed the time allowance.

Place [Qwen3-4B Q4_K_M](https://huggingface.co/Qwen/Qwen3-4B-GGUF) at `grammar/Qwen3-4B-Q4_K_M.gguf` and extract the [llama.cpp Windows CPU x64 package](https://github.com/ggml-org/llama.cpp/releases/tag/b13728) into `grammar/cpu/` so it contains `llama-server.exe` and its DLLs. The grammar folder goes beside the TTS model directory passed to `--model`. Keep these downloads outside source control.

Selecting an AI mode starts a CPU-only server on loopback with a per-session key. Each window keeps its own editor warm until you quit. Close unused windows to free memory.
