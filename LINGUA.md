# Install and use Lingua Desktop on Linux

## Download the AppImage

For Linux x86-64 desktops, download the AppImage and SHA256SUMS from [GitHub Releases](https://github.com/cl0udx18/LinguaDesktop/releases/latest). Use a normal desktop session with graphics drivers. In the directory containing both files, run

```bash
sha256sum -c SHA256SUMS
chmod +x LinguaDesktop-1.0.0-x86_64.AppImage
./LinguaDesktop-1.0.0-x86_64.AppImage
```

If the checksum fails, stop and download both files from the same release. If FUSE is unavailable or the system blocks mounting, allow about 1 GiB of temporary space and run

```bash
./LinguaDesktop-1.0.0-x86_64.AppImage --appimage-extract-and-run
```

Quit an older Lingua instance before starting this one. On first launch, enter your own API ID and hash from [my.telegram.org](https://my.telegram.org) in the setup dialog. The application downloads about 238 MB of Argos models and verifies them before extraction. The models, credentials and login session persist in `~/.local/share/lingua-desktop/`. Keep this directory private. You can replace the AppImage to update the client.

Sign in with Telegram and go to [Translate a chat](#5-translate-a-chat). The rest of the build steps are optional for AppImage users.

## Build from source

Start with a Linux x86-64 machine, Git, Docker with access to its daemon, Python 3.11 or newer with venv and pip, and Jinja2. Use a terminal for the commands below. A full Telegram Desktop build requires substantial disk space and time. Keep the checkout in a path without spaces. You do not need your Telegram credentials during compilation.

## 1. Get the source

```bash
git clone --recurse-submodules https://github.com/cl0udx18/LinguaDesktop.git
cd LinguaDesktop
```

If you already cloned it without submodules, run `git submodule update --init --recursive`. The GitHub ZIP omits submodule contents. Run all remaining commands from the repository root.

## 2. Build the desktop client

These commands adapt the [upstream Docker build](docs/building-linux.md) to Lingua. The credentials and official repository commands in the upstream guide do not apply here. Run Docker as your regular user. The first command prepares the compiler image.

```bash
./Telegram/build/prepare/linux.sh
docker run --rm -it \
  -u "$(id -u)" \
  -v "$PWD:/usr/src/tdesktop" \
  -e CONFIG=Debug -e CMAKE_BUILD_PARALLEL_LEVEL=4 \
  tdesktop:centos_env \
  /usr/src/tdesktop/Telegram/build/docker/centos_env/build.sh \
  -DDESKTOP_APP_DISABLE_AUTOUPDATE=ON -DDESKTOP_APP_ENABLE_LTO=OFF
```

Locate the resulting binary and install it with its matching widget helper. The helper must stay in the directory layout chosen at build time.

```bash
bash lingua/install-client.sh out
```

For a native Linux build with the matching Telegram Desktop dependencies already installed, use the following instead of Docker. This is the layout used on Arch Linux. The native build needs the version-matched tg_owt, tde2e, Telegram Rust libraries and generated headers on your CMake search path. A stock CMake installation alone is insufficient.

```bash
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug \
  -DCMAKE_INSTALL_PREFIX=/usr -DCMAKE_INSTALL_LIBEXECDIR=lib \
  -DDESKTOP_APP_USE_PACKAGED_FONTS=ON -DDESKTOP_APP_DISABLE_AUTOUPDATE=ON \
  -DDESKTOP_APP_ENABLE_LTO=OFF
cmake --build build --target Telegram --parallel 4
bash lingua/install-client.sh build
```

## 3. Install and test the local translator

```bash
./lingua/setup.sh
lingua/.venv/bin/python lingua/test_worker.py
```

Setup creates an isolated Python environment, installs the pinned dependencies and verifies both downloaded model archives with SHA-256. The three tests use sample text. They need no Telegram account. The models stay in `lingua/translate-*/`.

## 4. Sign in

1. Visit [my.telegram.org](https://my.telegram.org) and open **API development tools**. Register your own application if needed. [Telegram's registration guide](https://core.telegram.org/api/obtaining_api_id) explains the process.
2. Run `./lingua/run.sh` as your regular user. Enter your numeric API ID and 32-character API hash when prompted. The hash is hidden in the terminal.
3. Choose **Start Messaging** and complete Telegram's normal QR or phone login. Never send anyone your login code or password.

The launcher creates a separate profile in `~/.local/share/lingua-desktop/`. The API ID and hash are stored in plain text in the owner-only file `api`. Session data lives under `tdata/`. Keep this directory private. Do not import another client's session or include logs, credentials or profile files in issues.

## 5. Translate a chat

Open a chat you have permission to process, select **Translate offline**, and confirm. Visible incoming Russian and Arabic posts and captions are translated to English in batches. When a title is translated, the channel list and chat header show English followed by the original name. This affects only your local display. Linked labels keep their original destinations and mentions are preserved. Scroll to translate earlier posts. Choose **Show original** to stop. This setting is kept in memory for that chat. Verify names, numbers and links against the original.

Only the **Translate offline** bar uses this local pipeline. The built-in context menu translation is separate. Review [Telegram’s API terms](https://core.telegram.org/api/terms) and [content licensing rules](https://telegram.org/tos/content-licensing), including the restrictions on machine learning. Confirming the dialog does not grant permission.

## Troubleshooting

- **AppImage model setup failed.** Check that you can reach argos-net.com, have trusted system CA certificates and enough disk space. Restart the AppImage. For a damaged model, quit first and move only the affected model folder under `~/.local/share/lingua-desktop/models/` aside. Leave the rest of the profile intact.

- **Missing client or translator.** Complete steps 2 and 3. Keep the executable, worker and Python environment together in the checkout.
- **Build runs out of memory.** Reduce the parallelism from 4 to 2 and repeat the build command.
- **Originals stay visible.** Check the language, run the tests in step 3 and restart the client. A failed batch leaves the original visible. If a model directory is incomplete, move it aside and rerun setup.
- **Incorrect app credentials.** Quit Lingua, move the profile's `api` file to a private backup outside the checkout and launch again. Leave `tdata` alone.
- **Updates.** This build does not update itself. Review upstream security fixes and rebuild from a trusted, updated source before continuing to use it.
