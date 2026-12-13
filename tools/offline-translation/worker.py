"""Offline-only chat translator. ASCII pipe protocol; never records chat."""
import os
import re
import sys
from pathlib import Path

os.environ['OMP_NUM_THREADS'] = '1'
os.environ['OPENBLAS_NUM_THREADS'] = '1'
os.environ['RAYON_NUM_THREADS'] = '1'
try:
    import ctranslate2
    import sentencepiece
    from lingua import Language, LanguageDetectorBuilder
except Exception:
    # Startup exceptions happen before any chat is read. Keep that diagnostic only.
    import traceback
    try:
        (Path(__file__).resolve().parent / 'startup-error.txt').write_text(
            traceback.format_exc(), encoding='utf-8')
    except OSError:
        pass
    raise

HOME = Path(__file__).resolve().parent
LANGUAGES = {'ru': Language.RUSSIAN, 'de': Language.GERMAN,
             'fr': Language.FRENCH, 'es': Language.SPANISH}
AVAILABLE = {code: lang for code, lang in LANGUAGES.items()
             if any((HOME / 'models' / code / t).is_file() for t in ('sentencepiece.model', 'bpe.model'))}
DETECTOR = LanguageDetectorBuilder.from_languages(
    Language.ENGLISH, *AVAILABLE.values()).build()  # high accuracy: low mode misreads short chat
CACHE = {}


class BPETokenizer:
    def __init__(self, root, code):
        from sacremoses import MosesTokenizer, MosesDetokenizer, MosesPunctNormalizer
        from subword_nmt.apply_bpe import BPE
        self.tokenizer = MosesTokenizer(code)
        self.detokenizer = MosesDetokenizer('en')
        self.normalizer = MosesPunctNormalizer(code)
        with (root / 'bpe.model').open(encoding='utf-8') as source:
            self.bpe = BPE(source)

    def encode(self, text, out_type=str):
        return self.bpe.segment_tokens(self.tokenizer.tokenize(self.normalizer.normalize(text)))

    def decode(self, tokens):
        return self.detokenizer.detokenize(' '.join(tokens).replace('@@ ', '').split())


# Whole calls only: matching fragments could turn a prohibition into an order.
CALLS = {
    'ru': {'нет массы': 'No mass', 'нет энергии': 'No energy',
           'не хватает массы': 'Not enough mass', 'не хватает энергии': 'Not enough energy',
           'не давай массу': "Don't send mass", 'не строй там': "Don't build there",
           'не атакуй': "Don't attack", 'не атакуйте': "Don't attack",
           'не стреляй': "Don't fire", 'помоги': 'Help me', 'помогите': 'Help me'},
    'de': {'nicht angreifen': "Don't attack", 'nicht schießen': "Don't fire",
           'ich brauche masse': 'I need mass', 'hilfe': 'Help'},
    'fr': {'ne pas attaquer': "Don't attack", 'ne pas tirer': "Don't fire",
           'besoin de masse': 'Need mass', 'besoin d’énergie': 'Need energy',
           'pas de masse': 'No mass', 'pas d’énergie': 'No energy'},
    'es': {'no ataques': "Don't attack", 'no ataquen': "Don't attack",
           'no dispares': "Don't fire", 'no tengo masa': 'I have no mass',
           'necesito masa': 'I need mass', 'dame masa': 'Send me mass',
           'envía masa': 'Send mass', 'ayuda': 'Help'},
}

# Keep tactical details intact, including their order. Do not guess at changed identifiers.
DETAIL = re.compile(r'@[\w.-]*\w|\b\w+_\w+\b|\b(?:s?acu|mex(?:es)?|t[1-4]|aa|tmd|smd|tml|asf)\b|\d+', re.I)
NEGATIVE = {'ru': r'не|нет|нельзя', 'de': r'nicht|kein(?:e|en|em|er|es)?',
            'fr': r'pas|jamais', 'es': r'no|nunca'}


def translate(text):
    if len(text.encode('utf-8')) > 2048 or sum(c.isalpha() for c in text) < 4:
        return '', ''
    call = ' '.join(text.lower().split()).replace("'", '’')
    phrase = call.rstrip('!.?')
    punctuation = call[len(phrase):]
    for code in AVAILABLE:
        if phrase in CALLS[code]:
            return code, CALLS[code][phrase] + punctuation
    request = re.fullmatch(r'(?:дай|скинь|передай)(?: мне)? (\d+ )?(масс[уы]?|энерги[ию])', phrase)
    if request and 'ru' in AVAILABLE:
        resource = 'mass' if request[2].startswith('масс') else 'energy'
        return 'ru', 'Send me ' + (request[1] or '') + resource + punctuation
    prose = DETAIL.sub(' ', text)
    if sum(c.isalpha() for c in prose) < 4:
        return '', ''
    scores = DETECTOR.compute_language_confidence_values(prose)
    if not scores or scores[0].language == Language.ENGLISH or scores[0].value < .75:
        return '', ''
    english = next((s.value for s in scores if s.language == Language.ENGLISH), 0)
    if scores[0].value - english < .5:  # English slang often scores close behind
        return '', ''
    code = next((c for c, lang in AVAILABLE.items() if lang == scores[0].language), None)
    if not code:
        return '', ''
    if code not in CACHE:
        root = HOME / 'models' / code
        CACHE[code] = (ctranslate2.Translator(str(root / 'model'), device='cpu',
                       # This older Spanish model produces invalid output when quantized.
                       compute_type='float32' if code == 'es' else 'int8', intra_threads=1, inter_threads=1),
                       sentencepiece.SentencePieceProcessor(model_file=str(root / 'sentencepiece.model'))
                       if (root / 'sentencepiece.model').is_file() else BPETokenizer(root, code))
    model, tokenizer = CACHE[code]
    tokens = tokenizer.encode(text, out_type=str)
    if len(tokens) > 256:
        return '', ''
    result = model.translate_batch([tokens], beam_size=3, max_input_length=256,
                                   max_decoding_length=256)[0]
    if len(result.hypotheses[0]) >= 256:
        return '', ''
    output = tokenizer.decode(result.hypotheses[0]).replace('\u2581', ' ')
    if DETAIL.findall(text.lower()) != DETAIL.findall(output.lower()):
        return '', ''
    if re.search(r'\b(?:масс[ауы]?|masse|masa)\b', prose, re.I) and not re.search(r'\bmass\b', output, re.I):
        return '', ''
    if re.search(r'\b(?:' + NEGATIVE[code] + r')\b', prose, re.I) and not re.search(
            r"\b(?:no|not|never|cannot|nothing|none|without)\b|n['’]t\b", output, re.I):
        return '', ''
    return code, output.replace('\n', ' ').replace('\r', ' ').strip()


def main():
    for line in sys.stdin.buffer:
        request = '0'
        try:
            if len(line) > 4200:
                continue
            request, encoded = line.decode('ascii').strip().split('\t', 1)
            if not request.isdecimal() or len(request) > 10:
                continue
            language, result = translate(bytes.fromhex(encoded).decode('utf-8'))
        except Exception:
            language, result = '', ''
        sys.stdout.buffer.write(f'{request}\t{language}\t{result.encode("utf-8").hex()}\n'.encode('ascii'))
        sys.stdout.buffer.flush()


if __name__ == '__main__':
    main()
