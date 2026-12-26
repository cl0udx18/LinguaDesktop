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
.venv/bin/python - <<'PY'
from hashlib import file_digest
from pathlib import Path
from tempfile import TemporaryDirectory
from subprocess import run
from zipfile import ZipFile

models = {
    'translate-ru_en-1_9': 'e9ba8bf722d10a4a4c39f74289d5938fd47eac08dbe4ed0afd22d89445a5c3ac',
    'translate-ar_en-1_0': 'bc98cd4e27ca1cebfae9b7086b2ebc635e4dbed45e7cb5f0891cb7d22feacfad',
}
for name, digest in models.items():
    if Path(name).is_dir():
        continue
    print(f'Downloading {name}…', flush=True)
    with TemporaryDirectory(dir='.') as tmp:
        archive = Path(tmp) / 'model.zip'
        run(['curl', '-fsSL', '--retry', '2', '-o', archive, f'https://argos-net.com/v1/{name}.argosmodel'], check=True)
        with archive.open('rb') as file:
            if file_digest(file, 'sha256').hexdigest() != digest:
                raise SystemExit('Unexpected model checksum. Download discarded.')
        with ZipFile(archive) as package:
            package.extractall(tmp)
        (Path(tmp) / ('ar_en' if name.startswith('translate-ar') else name)).rename(name)
PY
.venv/bin/python -c 'from translate import Translator; Translator()'
echo "Ready. Start Lingua with ./run.sh"
