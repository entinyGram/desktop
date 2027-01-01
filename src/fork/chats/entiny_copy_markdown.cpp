#include "entiny/chats/entiny_copy_markdown.h"

#include <QtCore/QUrl>
#include <algorithm>
#include <vector>

namespace Entiny {

QString MarkdownText(const TextWithEntities &source) {
	struct Span {
		int start;
		int end;
		QString open;
		QString close;
		bool literal;
		bool quote;
	};
	const auto &text = source.text;
	auto spans = std::vector<Span>();
	for (const auto &entity : source.entities) {
		const auto start = entity.offset();
		if (start < 0 || entity.length() <= 0
			|| start >= text.size() || entity.length() > text.size() - start) {
			continue;
		}
		const auto end = start + entity.length();
		auto open = QString();
		auto close = QString();
		auto literal = false;
		auto quote = false;
		switch (entity.type()) {
		case EntityType::Bold:
		case EntityType::Semibold: open = u"**"_q; break;
		case EntityType::Italic: open = u"_"_q; break;
		case EntityType::StrikeOut: open = u"~~"_q; break;
		case EntityType::Underline: open = u"<u>"_q; close = u"</u>"_q; break;
		case EntityType::Blockquote:
			quote = true;
			open = u"> "_q;
			break;
		case EntityType::CustomUrl: {
			const auto url = QUrl(entity.data());
			if (!url.isValid() || (url.scheme() != u"https"_q
				&& url.scheme() != u"http"_q && url.scheme() != u"tg"_q)) {
				continue;
			}
			open = u"["_q;
			close = u"](<"_q + url.toString(QUrl::FullyEncoded) + u">)"_q;
		} break;
		case EntityType::Pre:
		case EntityType::Code: {
			literal = true;
			const auto block = (entity.type() == EntityType::Pre);
			const auto body = QStringView(text).mid(start, end - start);
			auto longest = 0;
			auto run = 0;
			for (const auto ch : body) {
				run = (ch == u'`') ? run + 1 : 0;
				longest = std::max(longest, run);
			}
			const auto fence = QString(std::max(block ? 3 : 1, longest + 1), u'`');
			if (block) {
				const auto lang = entity.data();
				const auto before = start && text[start - 1] != u'\n';
				const auto after = end < text.size() && text[end] != u'\n';
				open = (before ? u"\n"_q : QString()) + fence + ((lang.contains(u'`') || lang.contains(u'\n')
					|| lang.contains(u'\r')) ? QString() : lang) + u'\n';
				close = (body.endsWith(u'\n') ? QString() : u"\n"_q)
					+ fence + (after ? u"\n"_q : QString());
			} else {
				const auto pad = (body.startsWith(u'`') || body.endsWith(u'`')
					|| (body.startsWith(u' ') && body.endsWith(u' ') && !body.trimmed().isEmpty()))
					? u" "_q : QString();
				open = fence + pad;
				close = pad + fence;
			}
		} break;
		default: continue;
		}
		if (close.isEmpty() && !quote) {
			close = open;
		}
		spans.push_back({ start, end, open, close, literal, quote });
	}
	std::stable_sort(spans.begin(), spans.end(), [](const Span &a, const Span &b) {
		if (a.start != b.start) return a.start < b.start;
		if (a.end != b.end) return a.end > b.end;
		return a.quote && !b.quote;
	});
	auto result = QString();
	auto stack = std::vector<const Span*>();
	auto next = spans.begin();
	auto quotes = 0;
	auto lineStart = true;
	for (auto i = 0; i <= text.size(); ++i) {
		while (!stack.empty() && stack.back()->end == i) {
			result += stack.back()->close;
			quotes -= stack.back()->quote;
			stack.pop_back();
		}
		if (i == text.size()) break;
		if (i && text[i - 1] == u'\n' && quotes) {
			result += u"> "_q;
		}
		while (next != spans.end() && next->start == i) {
			const auto span = &*next++;
			if (!stack.empty() && (stack.back()->literal || span->end > stack.back()->end)) {
				continue;
			}
			result += span->open;
			quotes += span->quote;
			stack.push_back(span);
		}
		const auto ch = text[i];
		const auto marker = lineStart && (ch == u'#' || ch == u'-' || ch == u'+'
			|| ch == u'=');
		if ((stack.empty() || !stack.back()->literal)
			&& (marker || u"\\`*_[]~<>"_q.contains(ch))) {
			result += u'\\';
		}
		result += ch;
		if (ch == u'\n') {
			lineStart = true;
		} else if (!ch.isSpace()) {
			lineStart = false;
		}
	}
	return result;
}

void CopyMarkdown(const TextForMimeData &source) {
	const auto result = source.rich.text.isEmpty()
		? source.expanded
		: MarkdownText(source.rich);
	if (!result.isEmpty()) {
		TextUtilities::SetClipboardText(TextForMimeData::Simple(result));
	}
}

}
