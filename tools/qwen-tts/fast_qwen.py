"""Single-stream, local Qwen3-TTS 12Hz Base inference on NVIDIA GPUs."""
from pathlib import Path
from threading import Lock
from unittest.mock import patch

import numpy as np
import soundfile as sf
import torch
from qwen_tts import Qwen3TTSModel
from transformers import DynamicCache, StaticCache


def sample(logits, temperature):
    # Same top-50 distribution as the Base model. Exponential sampling avoids
    # the host synchronization in the transformers generation loop.
    values, ids = logits.float().topk(50, dim=-1)
    noise = torch.empty_like(values).exponential_()
    return ids.gather(-1, (values / temperature - noise.log()).argmax(-1, keepdim=True))


class FrameGraph:
    """Capture one 80 ms speech frame, including the 15 residual codebooks."""

    def __init__(self, talker, capacity=768):
        self.t = talker
        self.cache = StaticCache(config=talker.config, max_cache_len=capacity)
        self.index = torch.arange(capacity, device='cuda')
        self.pos = torch.zeros(1, device='cuda', dtype=torch.long)
        self.token = torch.zeros((1, 1), device='cuda', dtype=torch.long)
        self.hidden = torch.zeros(1, 1, talker.config.hidden_size, device='cuda', dtype=talker.dtype)
        self.text = torch.zeros_like(self.hidden)
        self.eos = talker.config.codec_eos_token_id
        self.seen = torch.zeros(1, talker.config.vocab_size, device='cuda', dtype=torch.bool)
        self.banned = torch.zeros_like(self.seen)
        self.banned[:, -1024:] = True
        self.banned[:, self.eos] = False
        self.graph = None

    def choose(self, hidden, allow_end=True):
        logits = self.t.codec_head(hidden)[:, -1].float()
        penalty = torch.where(logits < 0, logits * 1.05, logits / 1.05)
        logits = torch.where(self.seen, penalty, logits).masked_fill(self.banned, -torch.inf)
        if not allow_end:
            logits[:, self.eos] = -torch.inf
        return sample(logits, 0.8)

    def step(self):
        predictor = self.t.code_predictor
        embeddings = [self.t.get_input_embeddings()(self.token)]
        x = torch.cat([self.hidden, embeddings[0]], dim=1)
        codes = [self.token]
        local = DynamicCache()
        for i, head in enumerate(predictor.lm_head):
            # The first call consumes two positions. All subsequent queries
            # can attend to the entire prefix of this frame.
            y = predictor.model(inputs_embeds=predictor.small_to_mtp_projection(x),
                                attention_mask={'full_attention': None},
                                past_key_values=local, use_cache=True)
            code = sample(head(y.last_hidden_state[:, -1]), 0.9)
            codes.append(code)
            x = predictor.get_input_embeddings()[i](code)
            embeddings.append(x)
        frame = torch.cat(codes, dim=1)
        summed = torch.cat(embeddings, dim=1).sum(1, keepdim=True) + self.text
        mask = (self.index <= self.pos).view(1, 1, 1, -1)
        out = self.t.model(inputs_embeds=summed, past_key_values=self.cache,
                           cache_position=self.pos, attention_mask=mask, use_cache=True)
        self.hidden.copy_(out.last_hidden_state)
        self.seen.scatter_(1, self.token, True)
        self.token.copy_(self.choose(self.hidden))
        self.pos.add_(1)
        return frame

    def capture(self):
        stream = torch.cuda.Stream()
        stream.wait_stream(torch.cuda.current_stream())
        with torch.cuda.stream(stream):
            for _ in range(3):
                self.step()
            graph = torch.cuda.CUDAGraph()
            with torch.cuda.graph(graph, stream=stream):
                self.output = self.step()
            self.graph = graph
        torch.cuda.current_stream().wait_stream(stream)

    def frames(self, inputs_embeds, trailing_text_hidden, tts_pad_embed, limit):
        n = inputs_embeds.shape[1]
        if n + limit > len(self.index):
            raise ValueError("Text and reference exceed the frame cache. Split the message.")
        self.cache.reset()
        self.seen.zero_()
        self.pos.fill_(n)
        positions = self.index[:n]
        mask = self.index[None, :] <= positions[:, None]
        out = self.t.model(inputs_embeds=inputs_embeds, attention_mask=mask[None, None],
                           cache_position=positions, past_key_values=self.cache, use_cache=True)
        self.hidden.copy_(out.last_hidden_state[:, -1:])
        self.token.copy_(self.choose(self.hidden, allow_end=False))
        for i in range(limit):
            if self.token.item() == self.eos:
                if i == 1:
                    self.token.copy_(self.choose(self.hidden, allow_end=False))
                else:
                    return
            self.text.copy_(trailing_text_hidden[:, i:i+1] if i < trailing_text_hidden.size(1) else tts_pad_embed)
            self.graph.replay()
            yield self.output.clone()
        if self.token.item() != self.eos:
            raise ValueError("Speech reached the frame limit. Split the message or increase the limit.")


class Voice:
    """One loaded voice. Each callback receives mono float32 PCM at 24 kHz."""

    @torch.inference_mode()
    def __init__(self, model, reference, transcript):
        self.lock = Lock()
        self.q = Qwen3TTSModel.from_pretrained(str(Path(model).resolve()), device_map='cuda:0',
                                               dtype=torch.bfloat16, attn_implementation='sdpa',
                                               local_files_only=True)
        if (self.q.model.config.tts_model_type != 'base' or
                self.q.model.talker.config.num_code_groups != 16 or
                self.q.model.speech_tokenizer.model.decode_upsample_rate != 1920):
            raise ValueError('Use the Qwen3-TTS 12Hz Base model.')
        self.prompt = self.prepare_prompt(reference, transcript)
        self.graph = FrameGraph(self.q.model.talker)
        self.decoder = self.q.model.speech_tokenizer.model.decoder
        self.graph.capture()
        # Prime convolution kernels without speaking or recording anything.
        ref_codes = self.prompt[0].ref_code
        self.decoder(ref_codes[-31:].T.unsqueeze(0))
        torch.cuda.synchronize()

    @torch.inference_mode()
    def prepare_prompt(self, reference, transcript):
        wave, rate = sf.read(reference, dtype='float32')
        if wave.ndim == 2:
            wave = wave.mean(axis=1)
        return self.q.create_voice_clone_prompt(ref_audio=(wave, rate), ref_text=transcript,
                                                x_vector_only_mode=False)

    def _prepare(self, text):
        # Reuse Qwen's own language, reference and text packing. Stop at the
        # talker boundary, before the stock whole-utterance decoder runs.
        class Packed(Exception):
            pass

        def receive(**inputs):
            raise Packed(inputs)

        with patch.object(self.q.model.talker, 'generate', receive):
            try:
                self.q.generate_voice_clone(text=text, language='English', voice_clone_prompt=self.prompt)
            except Packed as result:
                return result.args[0]
        raise RuntimeError('Unsupported qwen-tts generation API')

    @torch.inference_mode()
    def speak(self, text, emit, limit=384):
        if not text.strip() or limit < 1:
            raise ValueError('Expected text and a positive frame limit')
        with self.lock:
            inputs = self._prepare(text)
            frames = self.graph.frames(inputs['inputs_embeds'], inputs['trailing_text_hidden'],
                                       inputs['tts_pad_embed'], limit)
            # Use the decoder's native 25-frame left context. Discard all
            # context audio so the reference itself is never played.
            context = self.prompt[0].ref_code[-25:].to('cuda')
            batch = []
            for frame in frames:
                batch.append(frame)
                if len(batch) == 6:
                    context = self._decode(context, batch, emit)
                    batch.clear()
            if batch:
                self._decode(context, batch, emit)

    def _decode(self, context, batch, emit):
        ids = torch.cat([context, *batch], dim=0)
        pcm = self.decoder(ids.T.unsqueeze(0))[0, 0]
        pcm = pcm[len(context) * self.decoder.total_upsample:].float().cpu().numpy()
        emit(np.clip(pcm, -1, 1))
        return ids[-25:]
