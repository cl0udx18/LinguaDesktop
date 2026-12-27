/*
This file is part of Telegram Desktop,
the official desktop application for the Telegram messaging service.

For license and copyright information please follow this link:
https://github.com/telegramdesktop/tdesktop/blob/master/LEGAL
*/
#pragma once

#include "spellcheck/spellcheck_types.h"

#ifdef Q_OS_LINUX
#include "platform/linux/lingua_provider.h"
#endif

class History;

class HistoryTranslation final {
public:
	HistoryTranslation(
		not_null<History*> history,
		const LanguageId &offerFrom);

	void offerFrom(LanguageId id);
	[[nodiscard]] LanguageId offeredFrom() const;

	void translateTo(LanguageId id);
	[[nodiscard]] LanguageId translatedTo() const;

#ifdef Q_OS_LINUX
	[[nodiscard]] const QString &displayName() const;
#endif

private:
	const not_null<History*> _history;

	LanguageId _offerFrom;
	LanguageId _translatedTo;
#ifdef Q_OS_LINUX
	Platform::LinguaProvider _provider;
	QString _original;
	QString _display;
#endif

};