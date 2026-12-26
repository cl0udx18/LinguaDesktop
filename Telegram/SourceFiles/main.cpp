/*
This file is part of Telegram Desktop,
the official desktop application for the Telegram messaging service.

For license and copyright information please follow this link:
https://github.com/telegramdesktop/tdesktop/blob/master/LEGAL
*/
#include "core/launcher.h"

#ifdef Q_OS_LINUX
#include "config.h"
#include <QtCore/QDir>
#include <QtCore/QFile>
#include <QtCore/QRegularExpression>
#endif

extern "C" {
#include <openssl/crypto.h>
} // extern "C"

int main(int argc, char *argv[]) {
	// OpenSSL's own atexit handler runs OPENSSL_cleanup() on the main thread
	// and frees the library globals while detached background tasks can still
	// be inside OpenSSL, so an ordinary quit can fault on a worker thread.
	// Suppressing that registration leaves the library state alive until the
	// process exits, which is the trade we want: the OS reclaims it anyway.
	OPENSSL_init_crypto(OPENSSL_INIT_NO_ATEXIT, nullptr);

#ifdef Q_OS_LINUX
	auto file = QFile(QDir::homePath() + u"/.local/share/lingua-desktop/api"_q);
	if (!file.open(QIODevice::ReadOnly)) {
		qWarning("Run lingua/run.sh to configure your Telegram API credentials.");
		return 1;
	}
	const auto values = file.read(128).trimmed().split(' ');
	file.close();
	ApiId = values.value(0).toInt();
	ApiHash = QString::fromLatin1(values.value(1));
	if (values.size() != 2 || ApiId <= 0
		|| !QRegularExpression(u"^[a-fA-F0-9]{32}$"_q).match(ApiHash).hasMatch()) {
		qWarning("Invalid Lingua API credentials.");
		return 1;
	}
#endif
	const auto launcher = Core::Launcher::Create(argc, argv);
	return launcher ? launcher->exec() : 1;
}
