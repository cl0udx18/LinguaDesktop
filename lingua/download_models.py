from hashlib import file_digest
from pathlib import Path
from tempfile import TemporaryDirectory
from urllib.request import Request, urlopen
from shutil import copyfileobj
import sys
from zipfile import ZipFile

models = {
    'translate-ru_en-1_9': 'e9ba8bf722d10a4a4c39f74289d5938fd47eac08dbe4ed0afd22d89445a5c3ac',
    'translate-ar_en-1_0': 'bc98cd4e27ca1cebfae9b7086b2ebc635e4dbed45e7cb5f0891cb7d22feacfad',
}
root = Path(sys.argv[1]) if len(sys.argv) > 1 else Path(__file__).resolve().parent
root.mkdir(mode=0o700, parents=True, exist_ok=True)
for name, digest in models.items():
    if (root / name).is_dir():
        continue
    print(f'Downloading {name}…', flush=True)
    with TemporaryDirectory(dir=root) as tmp:
        archive = Path(tmp) / 'model.zip'
        request = Request(f'https://argos-net.com/v1/{name}.argosmodel', headers={'User-Agent': 'LinguaDesktop/1.0'})
        with urlopen(request, timeout=60) as data:
            with archive.open('wb') as output:
                copyfileobj(data, output)
        with archive.open('rb') as file:
            if file_digest(file, 'sha256').hexdigest() != digest:
                raise SystemExit('Unexpected model checksum. Download discarded.')
        with ZipFile(archive) as package:
            package.extractall(tmp)
        (Path(tmp) / ('ar_en' if name.startswith('translate-ar') else name)).rename(root / name)
