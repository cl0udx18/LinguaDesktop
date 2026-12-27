# Packaging the Linux x86-64 AppImage

The packaging script targets Arch Linux with the packaged-library build described in [LINGUA.md](../../LINGUA.md). Run from the repository root. Use a dedicated build prefix outside your personal directories, a clean staging directory, and the same pinned submodules as the release.

Apply the included patch to the lib_base submodule **before building**. It routes subprocess launches through the bundled loader wrapper. Then build the native Telegram target with Clang and Ninja. Use `-ffile-prefix-map` for absolute source paths in compiler diagnostics.

```bash
patch -p1 < lingua/appimage/loader.patch
# Follow the native build instructions in LINGUA.md before continuing.
build="$PWD/build"
stage="$(mktemp -d "$build/package.XXXXXXXX")"
UV_PYTHON_INSTALL_DIR="$stage/python" uv python install --no-bin 3.12.16
uv pip install --python "$stage"/python/cpython-3.12.16-linux-x86_64-gnu/bin/python3.12 \
  --target "$stage/deps" -r lingua/requirements.txt numpy==2.5.5 pyyaml==6.0.5
bash lingua/appimage/package.sh "$build" "$stage"
```

Use [appimagetool](https://github.com/AppImage/appimagetool/releases) and the [type 2 runtime](https://github.com/AppImage/type2-runtime/releases). Verify the tools against their published digests before running. For 1.0.0 the x86-64 tool SHA-256 was `e8c1169c4af66c3184d7ee110713d4be04befe671fa358e2c1591ee840553b03` and the runtime SHA-256 was `617aa77314d57c8b8e4fae9c3f0b35af7b30d5529cb69e98f64f92510ed98a46`.

```bash
ARCH=x86_64 appimagetool -n --runtime-file runtime-x86_64 "$stage/AppDir" LinguaDesktop-1.0.0-x86_64.AppImage
sha256sum LinguaDesktop-1.0.0-x86_64.AppImage > SHA256SUMS
```

The package includes the upstream widget helper, Qt plugins, Open Sans, Linux shared libraries, [standalone CPython](https://github.com/astral-sh/python-build-standalone), CTranslate2, SentencePiece, NumPy and PyYAML. The inventory and license files are under `usr/share/licenses` and the Python distribution directories inside the AppImage. The models are downloaded separately. Do not copy any live user profile or development virtual environment into AppDir.

For the native regression test, run `lingua/test-provider.sh "$build"` in the native build environment. Copy the resulting `provider_test` to a test directory beside a configured worker, models and Python environment. Execute it to check link metadata, UTF-16 offsets, English pass-through and channel title text. Run it in an empty directory with the argument `missing` to test worker failure. Keep test binaries out of the published package.
