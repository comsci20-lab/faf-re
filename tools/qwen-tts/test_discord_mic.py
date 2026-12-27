"""Speech segmentation regressions. No GPU, audio device or profile required."""
import threading
import unittest
from unittest.mock import patch

from ai_editor import Editor, acceptable, localise
from discord_mic import speech_parts
from speech_cleanup import correct


class EditorTests(unittest.TestCase):
    def test_protects_numbers_names_and_negation(self):
        original = "Microchip don't send 3 T3 engies to @Scout_2"
        self.assertTrue(acceptable(original, "Microchip, do not send 3 T3 engies to @Scout_2."))
        for old, new in [('3 T3', '5 T3'), ('engies', 'engineers'), ("don't", ''), ('@Scout_2', '@Scout_1')]:
            self.assertFalse(acceptable(original, original.replace(old, new)))

    def test_local_spelling_leaves_handles_alone(self):
        self.assertEqual(localise('My favorite color is blue, @color.', True),
                         'My favourite colour is blue, @color.')
        self.assertEqual(localise('Armour and defence.', False), 'Armor and defense.')

    def test_fallback_and_off(self):
        editor = Editor('model')
        cancel = threading.Event()
        with patch.object(editor, 'generate', side_effect=TimeoutError), patch('ai_editor.correct', return_value='Basic fix'):
            self.assertEqual(editor.edit('input', 'Off', True, cancel), ('input', ''))
            text, warning = editor.edit('input', 'AI Natural', True, cancel)
            self.assertEqual(text, 'Basic fix')
            self.assertIn('Basic', warning)

    def test_cancel_is_not_a_fallback(self):
        with patch.object(Editor, 'generate', side_effect=InterruptedError):
            with self.assertRaises(InterruptedError):
                Editor('model').edit('input', 'AI Grammar', True, threading.Event())


class SpeechCleanupTests(unittest.TestCase):
    def test_common_errors_without_dictionary(self):
        with patch('speech_cleanup._dictionary', side_effect=OSError):
            self.assertEqual(correct('i dont no if teh bommers are heading towads our bsae. we should of sent the the ACU.'),
                             "I don't know if the bombers are heading towards our base. We should have sent the ACU.")

    def test_preserves_identifiers_and_game_terms(self):
        self.assertEqual(correct('DJ @teh https://teh.test 2v2 T3 engies Cybran ACU FAF Team_1'),
                         'DJ @teh https://teh.test 2v2 T3 engies Cybran ACU FAF Team_1')

    def test_grammar_and_paragraphs(self):
        self.assertEqual(correct("they was here.\nhe dont have anyting."),
                         "They were here.\nHe doesn't have anything.")


class SpeechPartsTests(unittest.TestCase):
    def test_prefers_sentences_to_splitting_a_word(self):
        first = 'Ready? ' + 'testing ' * 23 + 'All clear.'
        second = 'There are about thirty strategic bombers.'
        self.assertEqual(list(speech_parts(first + '\n' + second)), [first, second])

    def test_long_script_preserves_paragraphs(self):
        paragraphs = ['First line. ' + 'test ' * 20 + 'Done.', 'Next line. ' + 'test ' * 20 + 'End.']
        self.assertEqual(list(speech_parts('\n\n'.join(paragraphs))), paragraphs)

    def test_bounded_without_losing_words(self):
        for text in ['word ' * 81, 'a' * 220 + ' next', 'example ' * 60, 'short. One take.']:
            parts = list(speech_parts(text))
            self.assertEqual(' '.join(parts), text.strip())
            self.assertTrue(all(len(x) <= 220 and len(x.split()) <= 40 for x in parts))
        self.assertEqual(list(speech_parts('short. One take.')), ['short. One take.'])

    def test_rejects_oversize_token_before_speaking(self):
        with self.assertRaises(ValueError):
            next(speech_parts('Ready. ' + 'x' * 221))


if __name__ == '__main__':
    unittest.main()
