"""One visible batch per invocation. Only message text crosses the pipe."""
import json
import sys
from translate import Translator, SCRIPT


def translate_batch(messages):
    if not isinstance(messages, list) or not all(isinstance(m, str) for m in messages):
        raise ValueError("Expected an array of messages")
    model = None
    results = []
    for text in messages:
        if not SCRIPT.search(text):
            results.append(None)
            continue
        model = model or Translator()
        results.append(model.translate(text))
    return results


if __name__ == "__main__":
    json.dump(translate_batch(json.load(sys.stdin.buffer)), sys.stdout)
