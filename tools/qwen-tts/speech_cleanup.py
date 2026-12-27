"""Conservative, local English corrections for outgoing speech only."""
from contextlib import contextmanager
import ctypes as c
import re
import uuid


# Keep Windows spelling objects on the speech worker's COM apartment.
def _call(obj, slot, *types):
    table = c.cast(obj, c.POINTER(c.POINTER(c.c_void_p))).contents
    return c.WINFUNCTYPE(c.HRESULT, c.c_void_p, *types)(table[slot])


@contextmanager
def _owned(ptr):
    try:
        yield ptr
    finally:
        if ptr:
            _call(ptr, 2)(ptr)  # IUnknown::Release


@contextmanager
def _dictionary():
    ole = c.OleDLL('ole32')
    # CoInitializeEx may report an existing apartment with a different model.
    hr = c.windll.ole32.CoInitializeEx(None, 0)
    if hr not in (0, 1, -2147417850):
        raise OSError('COM unavailable')
    try:
        cls = uuid.UUID('7ab36653-1796-484b-bdfa-e74f1db7c1dc').bytes_le
        iid = uuid.UUID('8e018a9d-2415-4677-bf08-794ea61f94bb').bytes_le
        with _owned(c.c_void_p()) as factory:
            ole.CoCreateInstance(cls, None, 1, iid, c.byref(factory))
            for language in ('en-AU', 'en-GB', 'en-US'):
                supported = c.c_int()
                _call(factory, 4, c.c_wchar_p, c.c_void_p)(factory, language, c.byref(supported))
                if supported.value:
                    with _owned(c.c_void_p()) as checker:
                        _call(factory, 5, c.c_wchar_p, c.c_void_p)(factory, language, c.byref(checker))
                        yield checker
                        return
            yield None
    finally:
        if hr >= 0:
            ole.CoUninitialize()


def _close_match(word, suggestion):
    if abs(len(word) - len(suggestion)) > 1:
        return False
    a, b = sorted((word, suggestion), key=len)
    i = next((i for i, (x, y) in enumerate(zip(a, b)) if x != y), len(a))
    if len(a) != len(b):
        return a[i:] == b[i + 1:]
    return a[i + 1:] == b[i + 1:] or a[i:i + 2][::-1] + a[i + 2:] == b[i:]


def _suggest(checker, word):
    with _owned(c.c_void_p()) as errors, _owned(c.c_void_p()) as error:
        _call(checker, 4, c.c_wchar_p, c.c_void_p)(checker, word, c.byref(errors))
        _call(errors, 3, c.c_void_p)(errors, c.byref(error))
        if not error:
            return word
    matches = set()
    with _owned(c.c_void_p()) as choices:
        _call(checker, 5, c.c_wchar_p, c.c_void_p)(checker, word, c.byref(choices))
        for _ in range(8):
            ptr = c.c_void_p()
            count = c.c_ulong()
            _call(choices, 3, c.c_ulong, c.c_void_p, c.c_void_p)(choices, 1, c.byref(ptr), c.byref(count))
            if not count.value:
                break
            try:
                suggestion = c.wstring_at(ptr)
            finally:
                c.windll.ole32.CoTaskMemFree(ptr)
            if re.fullmatch('[a-z]+', suggestion) and _close_match(word, suggestion):
                matches.add(suggestion)
    return next(iter(matches)) if len(matches) == 1 else word


_KEEP = set('faf scfa acu sacu aeon cybran seraphim uef mex mexes engi engies eco tml sml smd '
            'arty asfs asf strats strat rehost dualgap setons ras omw gg glhf pgen pgens '
            'microchip kokoro discord qwen mumma'.split())
_FIX = {
    'bomers': 'bombers', 'bommers': 'bombers', 'bsae': 'base', 'towads': 'towards',
    'bulding': 'building', 'strategc': 'strategic', 'stratigic': 'strategic',
    'anyting': 'anything', 'somthing': 'something', 'everyting': 'everything',
    'grammer': 'grammar', 'speeling': 'spelling', 'tommorow': 'tomorrow',
    'teh': 'the', 'taht': 'that', 'thier': 'their', 'recieve': 'receive', 'alot': 'a lot',
    'pleese': 'please', 'plese': 'please', 'becuase': 'because', 'freind': 'friend',
    'suport': 'support', 'eveyone': 'everyone', 'mesage': 'message', 'woud': 'would',
    'dont': "don't", 'doesnt': "doesn't", 'didnt': "didn't", 'cant': "can't",
    'couldnt': "couldn't", 'wouldnt': "wouldn't", 'shouldnt': "shouldn't",
    'isnt': "isn't", 'arent': "aren't", 'havent': "haven't", 'hasnt': "hasn't",
    'wasnt': "wasn't", 'werent': "weren't", 'youre': "you're", 'theyre': "they're",
    'im': "I'm", 'ive': "I've", 'i': 'I',
}
# Only replace complete tokens. Preserve identifiers, mentions, links and abbreviations.
_TOKEN = re.compile(r"(?<!\S)([a-zA-Z]+)(?=[.,!?;:]*?(?:\s|$))")
_RULES = (
    (r"(I|you|we|they) (don't|didn't) no(?= (?:if|what|where|when|why|how|whether))", r'\1 \2 know'),
    (r'(I) (?:is|are)', r'\1 am'),
    (r'(you|we|they) is', r'\1 are'),
    (r'(you|we|they) was', r'\1 were'),
    (r'(you|we|they|I) has', r'\1 have'),
    (r"(you|we|they|I) doesn't", r"\1 don't"),
    (r"(he|she|it) don't", r"\1 doesn't"),
    (r'(going|went|heading|headed|moving|coming) too (the|my|our|your|their)', r'\1 to \2'),
    (r'(he|she|it) have', r'\1 has'),
    (r'(would|could|should|might|must) of (?=been|had|done|gone|sent|seen|won|lost|got|built|taken|made)',
     r'\1 have '),
    (r'(the|a|an|to|and|is|are|my|your) \1', r'\1'),
)


def correct(text):
    fixes = {}

    def replace(match):
        word = match[0]
        if word in _FIX:
            return _FIX[word]
        if word.istitle() and word.lower() in _FIX:
            return _FIX[word.lower()].capitalize()
        if not re.fullmatch('[a-z]{5,32}', word) or word in _KEEP:
            return word
        if word not in fixes:
            fixes[word] = _suggest(checker, word) if checker else word
        return fixes[word]

    try:
        with _dictionary() as checker:
            result = _TOKEN.sub(replace, text)
    except OSError:
        checker = None
        result = _TOKEN.sub(replace, text)
    for pattern, replacement in _RULES:
        result = re.sub(r'(?<!\S)' + pattern + r'\b', replacement, result, flags=re.I)
    return re.sub(r"(^|[.!?]\s+|\n+)([a-z])(?=[a-z]+(?:'[a-z]+)?[.!?,;]*(?:\s|$))",
                  lambda m: m[1] + m[2].upper(), result)
