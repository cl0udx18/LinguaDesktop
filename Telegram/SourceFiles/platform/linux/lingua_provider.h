#pragma once

#include "translate_provider.h"

#include <QtCore/QCoreApplication>
#include <QtCore/QJsonArray>
#include <QtCore/QJsonDocument>
#include <QtCore/QProcess>
#include <QtCore/QPointer>
#include <QtCore/QTimer>

namespace Platform {

// Telegram offsets are UTF-16. Keep link targets in Qt and translate only
// the surrounding text and visible labels. Never infer targets from model output.
struct LinguaMessage {
	QString text;
	EntitiesInText links;

	void prepare(const TextWithEntities &source, QJsonArray &input) {
		text = source.text;
		auto offset = 0;
		for (const auto &entity : source.entities) {
			const auto type = entity.type();
			if (type != EntityType::Url && type != EntityType::CustomUrl
				&& type != EntityType::Mention && type != EntityType::MentionName
				&& type != EntityType::Email && type != EntityType::Code
				&& type != EntityType::Pre && type != EntityType::Hashtag
				&& type != EntityType::BotCommand) {
				continue;
			}
			if (!entity.validForText(text.size()) || entity.offset() < offset) {
				continue;
			}
			input.append(text.mid(offset, entity.offset() - offset));
			if (type == EntityType::CustomUrl) {
				input.append(text.mid(entity.offset(), entity.length()));
			}
			links.push_back(entity);
			offset = entity.offset() + entity.length();
		}
		input.append(text.mid(offset));
	}

	Ui::TranslateProviderResult restore(const QJsonArray &output, int &index) const {
		auto result = TextWithEntities();
		auto translated = false;
		const auto append = [&](int start, int length) {
			const auto value = output.at(index++).toString();
			translated |= !value.isEmpty();
			result.text += value.isEmpty() ? text.mid(start, length) : value;
		};
		auto offset = 0;
		for (const auto &link : links) {
			append(offset, link.offset() - offset);
			const auto start = int(result.text.size());
			if (link.type() == EntityType::CustomUrl) {
				append(link.offset(), link.length());
			} else {
				result.text += text.mid(link.offset(), link.length());
			}
			result.entities.push_back(EntityInText(
				link.type(), start, int(result.text.size()) - start, link.data()));
			offset = link.offset() + link.length();
		}
		append(offset, text.size() - offset);
		if (!translated) {
			return { .error = Ui::TranslateProviderError::Unknown };
		}
		return { .text = std::move(result) };
	}
};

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
		auto messages = std::vector<LinguaMessage>(requests.size());
		for (auto i = 0; i < requests.size(); ++i) {
			messages[i].prepare(requests[i].text, input);
		}
		const auto process = new QProcess(this);
		const auto count = input.size();
		const auto finish = [=](bool success) {
			process->deleteLater();
			const auto output = success
				? QJsonDocument::fromJson(process->readAllStandardOutput()).array()
				: QJsonArray();
			const auto guard = QPointer<QProcess>(process);
			auto index = 0;
			for (auto i = 0; i < messages.size(); ++i) {
				auto result = (output.size() == count)
					? messages[i].restore(output, index)
					: Ui::TranslateProviderResult{
						.error = Ui::TranslateProviderError::Unknown,
					};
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
