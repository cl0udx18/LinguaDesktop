#pragma once

#include "translate_provider.h"

#include <QtCore/QCoreApplication>
#include <QtCore/QJsonArray>
#include <QtCore/QJsonDocument>
#include <QtCore/QProcess>
#include <QtCore/QPointer>
#include <QtCore/QTimer>

namespace Platform {

class LinguaProvider final : public QObject, public Ui::TranslateProvider {
public:
	bool supportsMessageId() const override {
		return false;
	}

	void request(
			Ui::TranslateProviderRequest request,
			LanguageId to,
			Fn<void(Ui::TranslateProviderResult)> done) override {
		requestBatch({ std::move(request) }, to, [=](
				int, Ui::TranslateProviderResult result) {
			done(std::move(result));
		}, [] {});
	}

	void requestBatch(
			std::vector<Ui::TranslateProviderRequest> requests,
			const LanguageId &to,
			Fn<void(int, Ui::TranslateProviderResult)> doneOne,
			Fn<void()> doneAll) override {
		auto input = QJsonArray();
		for (const auto &request : requests) {
			input.append(request.text.text);
		}
		const auto process = new QProcess(this);
		const auto count = input.size();
		const auto finish = [=](bool success) {
			process->deleteLater();
			const auto output = success
				? QJsonDocument::fromJson(process->readAllStandardOutput()).array()
				: QJsonArray();
			const auto guard = QPointer<QProcess>(process);
			for (auto i = 0; i < count; ++i) {
				auto result = Ui::TranslateProviderResult();
				const auto text = (output.size() == count)
					? output.at(i).toString()
					: QString();
				if (!text.isEmpty()) {
					result.text = TextWithEntities{ .text = text };
				} else {
					result.error = Ui::TranslateProviderError::Unknown;
				}
				doneOne(i, std::move(result));
				if (!guard) {
					return;
				}
			}
			doneAll();
		};
		if (to.language() != QLocale::English || input.isEmpty()) {
			finish(false);
			return;
		}
		connect(process, &QProcess::errorOccurred, this, [=](auto error) {
			if (error == QProcess::FailedToStart) {
				finish(false);
			}
		});
		connect(process, &QProcess::finished, this, [=](
				int code, QProcess::ExitStatus status) {
			finish(status == QProcess::NormalExit && code == 0);
		});
		const auto dir = QCoreApplication::applicationDirPath();
		QTimer::singleShot(90000, process, &QProcess::kill);
		process->start(dir + u"/.venv/bin/python"_q, {
			u"-E"_q, u"-s"_q, dir + u"/worker.py"_q });
		process->write(QJsonDocument(input).toJson(QJsonDocument::Compact));
		process->closeWriteChannel();
	}
};

} // namespace Platform
