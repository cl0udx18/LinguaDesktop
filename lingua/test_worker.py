import json
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest
from unittest.mock import patch

import translate
from worker import translate_batch


class OfflineTest(unittest.TestCase):
    def test_real_pipe(self):
        post = "Привет мир!\nمرحبا بالعالم https://example.org/a @test tg://resolve?domain=sample t.me/test/1 `<b>`"
        result = subprocess.run(
            [sys.executable, "-E", "-s", str(Path(__file__).with_name("worker.py"))],
            input=json.dumps(["Already English", post, "خبر هام بشأن تعطيل حسابات فيس"]),
            capture_output=True, text=True, check=True, timeout=60)
        original, mixed, arabic = json.loads(result.stdout)
        self.assertIsNone(original)
        self.assertIn("Hello", mixed)
        self.assertIn("\n", mixed)
        self.assertIn("https://example.org/a @test tg://resolve?domain=sample t.me/test/1 `<b>`", mixed)
        self.assertIn("Facebook", arabic)
        self.assertIsNone(translate.SCRIPT.search(mixed + arabic))

    def test_missing_models(self):
        with tempfile.TemporaryDirectory() as folder, patch.object(translate, "ROOT", Path(folder)):
            self.assertEqual(translate_batch(["hello"]), [None])
            with self.assertRaises((OSError, RuntimeError)):
                translate_batch(["Привет"])

    def test_invalid_input(self):
        with self.assertRaises(ValueError):
            translate_batch([None])


if __name__ == "__main__":
    unittest.main()
