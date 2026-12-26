# Lingua Desktop

An unofficial Linux client using the Telegram API, based on [Telegram Desktop v7.5.4](https://github.com/telegramdesktop/tdesktop/tree/v7.5.4). Read Russian and Arabic posts in English without leaving the chat.

**[Build, sign in and translate your first chat →](LINGUA.md)**

![Lingua Desktop welcome screen](lingua/preview.png)

Choose **Translate offline** at the top of a chat to translate incoming text and media captions as you scroll. Choose **Show original** to switch back. The local translation bar works without a Premium subscription. Telegram’s native chat list, replies and media viewer stay in the same window.

## How it works

The [Qt provider](Telegram/SourceFiles/platform/linux/lingua_provider.h) sends batches of text to a [local Python worker](lingua/worker.py) over a pipe. CTranslate2 and SentencePiece run two Argos models on the CPU. There is no cloud fallback for the offline bar. Telegram messaging and other online features still need the network. The standard right-click Translate command uses a separate path.

This is a source release. The build downloads dependencies, and setup downloads checksum-verified models. Bring your own Telegram API credentials at first launch. Keep your profile and login codes private.

## Scope and attribution

Linux only. Translations can miss context, formatting or links. Images, audio and video are outside the translator's scope. This build has no automatic updates. Review [Telegram's API terms](https://core.telegram.org/api/terms) and [content licensing rules](https://telegram.org/tos/content-licensing) before use. Local processing alone does not grant permission to process other people's content.

This repository contains a standalone snapshot of [upstream commit be80088](https://github.com/telegramdesktop/tdesktop/commit/be80088b699f1e9e3f1a1c1f9cc7302d97978441) with Lingua changes. Upstream CI workflows and embedded API credentials are excluded. Third-party source dependencies are pinned through Git submodules. See [upstream acknowledgements](README.upstream.md), [LEGAL](LEGAL) and the [GPLv3 license with OpenSSL exception](LICENSE).
