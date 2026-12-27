#include "platform/linux/lingua_provider.h"

int main(int argc, char **argv) {
	QCoreApplication app(argc, argv);
	Platform::LinguaProvider provider;
	std::vector<Ui::TranslateProviderRequest> batch(3);
	auto &post = batch[0].text;
	post.text = u"📢 Привет мир! Новости https://t.me/a/123 @example"_q;
	const auto target = u"tg://resolve?domain=example&post=7"_q;
	const auto add = [&](EntityType type, QString label, QString data = {}) {
		post.entities.push_back(EntityInText(type, post.text.indexOf(label),
			label.size(), data));
	};
	add(EntityType::Bold, u"Новости"_q);
	add(EntityType::CustomUrl, u"Новости"_q, target);
	add(EntityType::Url, u"https://t.me/a/123"_q);
	add(EntityType::Mention, u"@example"_q);
	batch[1].text.text = u"Already English"_q;
	batch[2].text.text = u"Новости мира"_q;
	auto passed = 0;
	provider.requestBatch(std::move(batch), LanguageId{ QLocale::English },
		[&](int i, Ui::TranslateProviderResult result) {
			if (argc > 1 || i == 1) {
				passed += !result.text;
			} else if (i == 2) {
				passed += result.text && result.text->text.contains(
					u"news"_q, Qt::CaseInsensitive);
			} else if (result.text && result.text->entities.size() == 3) {
				const auto &text = result.text->text;
				const auto &links = result.text->entities;
				const auto label = [&](int j) {
					return text.mid(links[j].offset(), links[j].length());
				};
				passed += links[0].type() == EntityType::CustomUrl
					&& links[0].data() == target
					&& label(0).contains(u"news"_q, Qt::CaseInsensitive)
					&& label(1) == u"https://t.me/a/123"_q
					&& label(2) == u"@example"_q;
			}
		}, [&] { QTimer::singleShot(0, &app, &QCoreApplication::quit); });
	QTimer::singleShot(30000, &app, &QCoreApplication::quit);
	app.exec();
	return passed == 3 ? 0 : 1;
}
