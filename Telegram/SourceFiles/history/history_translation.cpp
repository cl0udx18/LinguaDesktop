/*
This file is part of Telegram Desktop,
the official desktop application for the Telegram messaging service.

For license and copyright information please follow this link:
https://github.com/telegramdesktop/tdesktop/blob/master/LEGAL
*/
#include "history/history_translation.h"

#include "data/data_changes.h"
#include "data/data_peer.h"
#include "history/history.h"
#include "main/main_session.h"

namespace {

using UpdateFlag = Data::HistoryUpdate::Flag;

} // namespace

HistoryTranslation::HistoryTranslation(
	not_null<History*> history,
	const LanguageId &offerFrom)
: _history(history) {
	this->offerFrom(offerFrom);
}

void HistoryTranslation::offerFrom(LanguageId id) {
	if (_offerFrom == id) {
		return;
	}
	_offerFrom = id;
	auto &changes = _history->session().changes();
	changes.historyUpdated(_history, UpdateFlag::TranslateFrom);
}

LanguageId HistoryTranslation::offeredFrom() const {
	return _offerFrom;
}

void HistoryTranslation::translateTo(LanguageId id) {
	if (_translatedTo == id) {
		return;
	}
	_translatedTo = id;
#ifdef Q_OS_LINUX
	if (id && _history->peer->isChannel()) {
		_original = _history->peer->name();
		_provider.request({ .text = { .text = _original } }, id,
			[this](Ui::TranslateProviderResult result) {
				if (result.text && result.text->text != _original) {
					_display = result.text->text + u" · "_q + _original;
					_history->updateChatListEntry();
					_history->session().changes().historyUpdated(
						_history, UpdateFlag::TranslatedTo);
				}
			});
	}
#endif
	auto &changes = _history->session().changes();
	changes.historyUpdated(_history, UpdateFlag::TranslatedTo);
}

LanguageId HistoryTranslation::translatedTo() const {
	return _translatedTo;
}

#ifdef Q_OS_LINUX
const QString &HistoryTranslation::displayName() const {
	const auto &name = _history->peer->name();
	return (_translatedTo && name == _original && !_display.isEmpty())
		? _display
		: name;
}
#endif
