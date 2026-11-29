#include "entiny/chats/entiny_text_cleaner.h"

#include "entiny/config/entiny_config.h"
#include "entiny/vault/entiny_vault.h"
#include "entiny/vault/entiny_vault_file.h"
#include "history/history.h"
#include "history/history_item.h"
#include "lang/lang_keys.h"
#include "styles/style_layers.h"
#include "styles/style_widgets.h"
#include "ui/layers/generic_box.h"
#include "ui/widgets/fields/input_field.h"
#include "ui/widgets/labels.h"

#include <QtCore/QRegularExpression>

namespace Entiny::TextCleaner {
namespace {

const auto kKey = u"regex_clean_patterns"_q;

using Ranges = std::vector<std::pair<int, int>>;
using Patterns = std::vector<QRegularExpression>;

Patterns Compile(const QString &lines) {
	auto result = Patterns();
	for (const auto &pattern : lines.split(u'\n')) {
		if (!pattern.isEmpty()) {
			result.emplace_back(pattern);
		}
	}
	return result;
}

struct Store {
	explicit Store(not_null<Main::Session*> session)
	: lines(QString::fromUtf8(Vault::Read(session->local(), kKey)))
	, patterns(Compile(lines)) {
	}

	void save() {
	}

	QString lines;
	Patterns patterns;
};

std::pair<int, int> Widen(const QString &text, int start, int finish) {
	const auto size = int(text.size());
	while (finish < size && (text[finish] == u' ' || text[finish] == u'\t')) {
		++finish;
	}
	const auto atStart = !start || text[start - 1] == u'\n';
	const auto atEnd = (finish == size) || (text[finish] == u'\n');
	if (atStart && atEnd) {
		if (finish < size) {
			++finish;
		} else if (start > 0) {
			--start;
		}
	}
	if (!start) {
		while (finish < size && text[finish].isSpace()) {
			++finish;
		}
	}
	if (finish == size) {
		while (start > 0 && text[start - 1].isSpace()) {
			--start;
		}
	}
	return { start, finish };
}

bool IsCombining(QChar character) {
	const auto c = character.unicode();
	return (c >= 0x0300 && c <= 0x036F)
		|| (c >= 0x1AB0 && c <= 0x1AFF)
		|| (c >= 0x1DC0 && c <= 0x1DFF)
		|| (c >= 0x20D0 && c <= 0x20FF && c != 0x20E3)
		|| (c >= 0xFE20 && c <= 0xFE2F);
}

void FindZalgo(const QString &text, Ranges &ranges) {
	auto start = -1;
	const auto size = int(text.size());
	for (auto i = 0; i != size; ++i) {
		if (IsCombining(text[i])) {
			if (start < 0) {
				start = i;
			}
		} else if (start >= 0) {
			if (i - start > 2) {
				ranges.emplace_back(start + 2, i);
			}
			start = -1;
		}
	}
	if (start >= 0 && size - start > 2) {
		ranges.emplace_back(start + 2, size);
	}
}

int Shift(int offset, const Ranges &ranges) {
	auto removed = 0;
	for (const auto &[start, finish] : ranges) {
		if (start >= offset) {
			break;
		}
		removed += std::min(finish, offset) - start;
	}
	return offset - removed;
}

}

TextWithEntities Clean(const HistoryItem &item, TextWithEntities text) {
	const auto regex = Config::RegexClean.current();
	const auto zalgo = Config::ZalgoFilter.current();
	if ((!regex && !zalgo) || item.isService() || text.empty()) {
		return text;
	}
	auto cuts = Ranges();
	if (regex) {
		const auto &store = Vault::ForSession<Store>(&item.history()->session());
		for (const auto &pattern : store.patterns) {
			if (!pattern.isValid()) {
				continue;
			}
			auto matches = pattern.globalMatch(text.text);
			while (matches.hasNext()) {
				const auto match = matches.next();
				if (match.capturedLength() > 0) {
					cuts.push_back(Widen(
						text.text,
						int(match.capturedStart()),
						int(match.capturedEnd())));
				}
			}
		}
	}
	if (zalgo) {
		FindZalgo(text.text, cuts);
	}
	if (cuts.empty()) {
		return text;
	}
	ranges::sort(cuts);
	auto merged = Ranges();
	for (const auto &[start, finish] : cuts) {
		if (merged.empty() || merged.back().second < start) {
			merged.emplace_back(start, finish);
		} else {
			merged.back().second = std::max(merged.back().second, finish);
		}
	}
	auto result = TextWithEntities();
	auto after = 0;
	result.text.reserve(text.text.size());
	for (const auto &[start, finish] : merged) {
		result.text.append(QStringView(text.text).mid(after, start - after));
		after = finish;
	}
	result.text.append(QStringView(text.text).mid(after));
	if (result.text.trimmed().isEmpty() && !item.media()) {
		return text;
	}
	for (const auto &entity : text.entities) {
		const auto start = Shift(entity.offset(), merged);
		const auto end = Shift(entity.offset() + entity.length(), merged);
		if (end > start) {
			result.entities.emplace_back(entity.type(), start, end - start, entity.data());
		}
	}
	return result;
}

void PatternsBox(
		not_null<Ui::GenericBox*> box,
		not_null<Main::Session*> session) {
	box->setTitle(tr::lng_entiny_regex_pattern());
	box->setWidth(st::boxWideWidth);
	box->addRow(object_ptr<Ui::FlatLabel>(
		box, tr::lng_entiny_regex_clean_info(), st::boxLabel));
	const auto input = box->addRow(object_ptr<Ui::InputField>(
		box,
		st::defaultInputField,
		Ui::InputField::Mode::MultiLine,
		tr::lng_entiny_regex_pattern_hint(),
		Vault::ForSession<Store>(session).lines));
	const auto error = box->addRow(object_ptr<Ui::FlatLabel>(
		box, QString(), st::boxLabel));
	box->addButton(tr::lng_settings_save(), [=] {
		const auto lines = input->getLastText();
		auto patterns = Compile(lines);
		for (const auto &pattern : patterns) {
			if (!pattern.isValid()) {
				error->setText(tr::lng_entiny_regex_pattern_error(
					tr::now, lt_error, pattern.errorString()));
				return;
			} else if (pattern.match(QString()).hasMatch()) {
				error->setText(tr::lng_entiny_regex_pattern_empty_match(tr::now));
				return;
			}
		}
		auto &store = Vault::ForSession<Store>(session);
		store.lines = lines;
		store.patterns = std::move(patterns);
		Vault::Write(session->local(), kKey, lines.toUtf8());
		box->closeBox();
	});
	box->addButton(tr::lng_cancel(), [=] { box->closeBox(); });
}

}
