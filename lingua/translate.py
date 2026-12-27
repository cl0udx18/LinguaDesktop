"""Russian and Arabic to English with local Argos models. No network calls."""
from pathlib import Path
import os
import re

import ctranslate2
import sentencepiece

ROOT = Path(os.environ.get('LINGUA_MODEL_DIR', Path(__file__).resolve().parent))
SCRIPT = re.compile(r'(?P<ru>[А-Яа-яЁё]+)|(?P<ar>[ء-ي]+)')
KEEP = re.compile(r'(`[^`\n]+`|(?:https?://|tg://|www\.|t\.me/|telegram\.(?:me|dog)/)\S+|(?<!\w)@\w+|\n+)', re.IGNORECASE)



def segments(text):
    """Split at script changes even when two languages share a line."""
    start = 0
    lang = None
    for match in SCRIPT.finditer(text):
        if lang and lang != match.lastgroup:
            yield lang, text[start:match.start()]
            start = match.start()
        lang = match.lastgroup
    yield lang, text[start:]


class Translator:
    def __init__(self):
        self.models = {}
        for lang, folder in [('ru', 'translate-ru_en-1_9'), ('ar', 'translate-ar_en-1_0')]:
            path = ROOT / folder
            tokenizer = sentencepiece.SentencePieceProcessor(model_file=str(path / 'sentencepiece.model'))
            model = ctranslate2.Translator(str(path / 'model'), device='cpu',
                                          compute_type='int8', intra_threads=4)
            self.models[lang] = tokenizer, model

    def translate(self, text):
        parts = []
        batches = {'ru': [], 'ar': []}
        for i, piece in enumerate(KEEP.split(text)):
            if i % 2:
                parts.append(piece)
                continue
            for sentence in re.split(r'(?<=[.!?؟…])(?=\s)', piece):
                for lang, span in segments(sentence):
                    if not lang:
                        parts.append(span)
                        continue
                    content = span.strip()
                    if lang == 'ar':
                        # The model confuses the colloquial Facebook abbreviation with Vegas.
                        content = re.sub(r'(\bحساب(?:ات)?\s+)(?:ال)?فيس(?:\s*بوك)?\b', r'\1Facebook', content)
                    parts.append(span[:len(span) - len(span.lstrip())])
                    tokenizer, _ = self.models[lang]
                    words = tokenizer.encode(content, out_type=str)
                    for start in range(0, len(words), 180):
                        if start:
                            parts.append(' ')
                        batches[lang].append((len(parts), words[start:start+180]))
                        parts.append('')
                    parts.append(span[len(span.rstrip()):])
        for lang, batch in batches.items():
            if batch:
                tokenizer, model = self.models[lang]
                indices, inputs = zip(*batch)
                outputs = model.translate_batch(list(inputs), beam_size=3, max_decoding_length=384,
                                                max_batch_size=8, repetition_penalty=1.1)
                for index, result in zip(indices, outputs):
                    parts[index] = tokenizer.decode(result.hypotheses[0])
        return ''.join(parts)
