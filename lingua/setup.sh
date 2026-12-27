#!/bin/sh
set -eu
cd "$(dirname "$0")"
if [ ! -x .venv/bin/python ]; then
    "${PYTHON:-python3}" -m venv .venv
fi
if .venv/bin/python -m pip --version >/dev/null 2>&1; then
    .venv/bin/python -m pip install -r requirements.txt
else
    uv pip install --python .venv/bin/python -r requirements.txt
fi
.venv/bin/python download_models.py
.venv/bin/python -c 'from translate import Translator; Translator()'
echo "Ready. Start Lingua with ./run.sh"
