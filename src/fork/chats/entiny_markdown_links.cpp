#include "entiny/chats/entiny_markdown_links.h"

#include "entiny/config/entiny_config.h"
#include "ui/text/text_entity.h"

#include <QtCore/QRegularExpression>
#include <QtCore/QUrl>

#include <algorithm>

namespace Entiny {

void ApplyMarkdownLinks(TextWithEntities &text) {
	if (!Config::MarkdownLinks.current() || !text.text.contains(u'[')) {
		return;
	}
	static const auto pattern = QRegularExpression(
		uR"link(\[([^\[\]\r\n]+)\]\(((?:https?|tg)://(?:[^\s()]|\([^\s()]*\))+)\))link"_q);
	auto matches = pattern.globalMatch(text.text);
	auto links = QList<QRegularExpressionMatch>();
	while (matches.hasNext()) {
		links.push_back(matches.next());
	}
	if (links.empty()) {
		return;
	}
	while (!links.empty()) {
		const auto match = links.takeLast();
		const auto start = int(match.capturedStart());
		const auto end = int(match.capturedEnd());
		const auto label = match.captured(1);
		const auto url = match.captured(2);
		const auto parsed = QUrl(url, QUrl::StrictMode);
		if (!parsed.isValid() || parsed.host().isEmpty()) {
			continue;
		}
		const auto overlaps = [&](const EntityInText &entity) {
			return entity.offset() < end && entity.offset() + entity.length() > start
				&& (entity.type() == EntityType::Code || entity.type() == EntityType::Pre
					|| entity.type() == EntityType::CustomUrl);
		};
		if (std::any_of(text.entities.cbegin(), text.entities.cend(), overlaps)) {
			continue;
		}
		const auto length = int(label.size());
		const auto remap = [&](int pos) {
			return (pos <= start) ? pos
				: (pos >= end) ? pos - (end - start - length)
				: std::min(pos - 1, start + length);
		};
		for (auto &entity : text.entities) {
			const auto from = remap(entity.offset());
			const auto till = remap(entity.offset() + entity.length());
			entity = EntityInText(entity.type(), from, till - from, entity.data());
		}
		text.entities.removeIf([](const EntityInText &entity) {
			return !entity.length();
		});
		text.text.replace(start, end - start, label);
		text.entities.push_back(EntityInText(EntityType::CustomUrl, start, length, url));
	}
	std::stable_sort(text.entities.begin(), text.entities.end(), [](
			const EntityInText &a, const EntityInText &b) {
		return a.offset() < b.offset()
			|| (a.offset() == b.offset() && a.length() > b.length());
	});
}

}
