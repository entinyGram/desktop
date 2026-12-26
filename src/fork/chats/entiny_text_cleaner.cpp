#include "entiny/chats/entiny_text_cleaner.h"
#include "base/timer.h"
#include "history/view/history_view_element.h"
#include "data/data_session.h"
#include "styles/style_menu_icons.h"
#include "ui/widgets/menu/menu_add_action_callback.h"
#include "window/window_session_controller.h"
#include "data/data_peer.h"
#include "base/flat_map.h"

#include "entiny/config/entiny_config.h"
#include "entiny/vault/entiny_vault.h"
#include "entiny/vault/entiny_vault_file.h"
#include "history/history.h"
#include "history/history_item.h"
#include "lang/lang_keys.h"
#include "styles/style_layers.h"
#include "styles/style_widgets.h"
#include "ui/boxes/single_choice_box.h"
#include "ui/layers/generic_box.h"
#include "ui/widgets/fields/input_field.h"
#include "ui/widgets/labels.h"

#include <QtCore/QRegularExpression>
#include <QtCore/QElapsedTimer>
#include <deque>
#include <map>
#include <set>

namespace Entiny::TextCleaner {
namespace {

const auto kKey = u"regex_clean_patterns"_q;

using Ranges = std::vector<std::pair<int, int>>;
constexpr auto kMaxPatterns = 64;
constexpr auto kMaxPatternLength = 4096;
constexpr auto kMaxInputLength = 65'536;
constexpr auto kBatchBudgetMs = 16;
constexpr auto kRuleBudgetMs = 4;
const auto kPeerPrefix = kKey + u"_"_q;

struct Rule {
	int number = 0;
	QRegularExpression pattern;
};

struct Ruleset {
	QString lines;
	std::vector<Rule> rules;
	std::set<int> inactive;
	std::set<int> limited;
};

Ruleset Compile(QString lines) {
	lines.replace(u"\r\n"_q, u"\n"_q);
	auto result = Ruleset();
	result.lines = std::move(lines);
	const auto split = result.lines.split(u'\n');
	const auto &prefix = []() -> const QRegularExpression& {
		static const auto expression = QRegularExpression(uR"((?:\(\*(?:UTF|UCP|NOTEMPTY(?:_ATSTART)?|NO_AUTO_POSSESS|NO_DOTSTAR_ANCHOR|NO_JIT|NO_START_OPT|LIMIT_(?:HEAP|MATCH|DEPTH|RECURSION)=[0-9]+|CR|LF|CRLF|ANY|ANYCRLF|NUL|BSR_ANYCRLF|BSR_UNICODE)\))*)"_q);
		return expression;
	}();
	for (auto i = 0; i != split.size(); ++i) {
		const auto &line = split[i];
		if (line.trimmed().isEmpty()) {
			continue;
		}
		if (line.size() > kMaxPatternLength || result.rules.size() >= kMaxPatterns) {
			result.inactive.insert(i + 1);
			continue;
		}
		const auto startOptions = prefix.match(line).capturedLength();
		auto guarded = line;
		guarded.insert(startOptions, u"(*LIMIT_MATCH=20000)(*LIMIT_DEPTH=256)"_q);
		auto pattern = QRegularExpression(std::move(guarded));
		const auto empty = pattern.match(QString());
		if (!pattern.isValid() || !empty.isValid() || empty.hasMatch()) {
			result.inactive.insert(i + 1);
			continue;
		}
		result.rules.push_back({ i + 1, std::move(pattern) });
	}
	return result;
}

struct Store {
	explicit Store(not_null<Main::Session*> session)
	: session(session)
	, refreshTimer([this] { refreshBatch(); }) {
		const auto add = [&](PeerId peer, QByteArray bytes) {
			if (bytes.isEmpty()) {
				return;
			}
			entries.emplace(peer, Compile(QString::fromUtf8(bytes)));
		};
		add(PeerId(), Vault::Read(session->local(), kKey));
		const auto files = Vault::PrepareReadPrefixed(session->local(), kPeerPrefix, 0)();
		for (auto i = files.cbegin(); i != files.cend(); ++i) {
			auto ok = false;
			const auto id = i.key().mid(kPeerPrefix.size()).toULongLong(&ok, 16);
			if (ok && id) {
				add(PeerId(id), i.value());
			}
		}
	}

	void save() {
	}

	void refreshBatch() {
		for (auto i = 0; i != 8 && !refresh.empty(); ++i) {
			const auto id = refresh.front();
			refresh.pop_front();
			if (const auto item = session->data().message(id)) {
				session->data().requestItemTextRefresh(item);
			}
		}
		if (!refresh.empty()) {
			refreshTimer.callOnce(1);
		}
	}

	const not_null<Main::Session*> session;
	std::map<PeerId, Ruleset> entries;
	std::deque<FullMsgId> refresh;
	base::Timer refreshTimer;
};

void RefreshChat(not_null<Main::Session*> session, PeerId peer) {
	const auto history = session->data().historyLoaded(peer);
	if (!history) {
		return;
	}
	auto &store = Vault::ForSession<Store>(session);
	std::erase_if(store.refresh, [=](FullMsgId id) { return id.peer == peer; });
	for (const auto &block : history->blocks) {
		for (const auto &view : block->messages) {
			store.refresh.push_back(view->data()->fullId());
		}
	}
	if (!store.refreshTimer.isActive()) {
		store.refreshTimer.callOnce(1);
	}
}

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
		const auto history = item.history();
		auto &entries = Vault::ForSession<Store>(&history->session()).entries;
		const auto validInput = text.text.size() <= kMaxInputLength
			&& QStringView(text.text).isValidUtf16();
		auto timer = QElapsedTimer();
		timer.start();
		const auto collect = [&](PeerId id) {
			const auto i = entries.find(id);
			if (!validInput || i == entries.end()) {
				return;
			}
			auto &ruleset = i->second;
			for (const auto &rule : ruleset.rules) {
				const auto started = timer.elapsed();
				if (started >= kBatchBudgetMs) {
					return;
				}
				const auto initialSize = cuts.size();
				auto limited = false;
				for (auto offset = qsizetype(); offset < text.text.size();) {
					const auto match = rule.pattern.match(
						text.text,
						offset,
						QRegularExpression::NormalMatch,
						QRegularExpression::DontCheckSubjectStringMatchOption);
					const auto finished = timer.elapsed();
					if (!match.isValid() || finished - started >= kRuleBudgetMs) {
						limited = true;
						break;
					} else if (!match.hasMatch()) {
						break;
					}
					offset = match.capturedEnd();
					if (match.capturedLength() > 0) {
						cuts.push_back(Widen(text.text, int(match.capturedStart()), int(offset)));
					} else if (offset < text.text.size()) {
						offset += text.text.at(offset).isHighSurrogate() ? 2 : 1;
					}
					if (finished >= kBatchBudgetMs) {
						return;
					}
				}
				if (limited) {
					cuts.resize(initialSize);
					ruleset.limited.insert(rule.number);
				}
			}
		};
		collect(PeerId());
		collect(history->peer->id);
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

static void RulesBox(
		not_null<Ui::GenericBox*> box,
		not_null<Main::Session*> session,
		PeerId peer) {
	box->setTitle(peer ? tr::lng_entiny_chat_regex_rules() : tr::lng_entiny_regex_pattern());
	box->setWidth(st::boxWideWidth);
	box->addRow(object_ptr<Ui::FlatLabel>(
		box, tr::lng_entiny_regex_clean_info(), st::boxLabel));
	auto &entries = Vault::ForSession<Store>(session).entries;
	const auto i = entries.find(peer);
	const auto input = box->addRow(object_ptr<Ui::InputField>(
		box,
		st::defaultInputField,
		Ui::InputField::Mode::MultiLine,
		tr::lng_entiny_regex_pattern_hint(),
		i != entries.end() ? i->second.lines : QString()));
	const auto warning = box->addRow(object_ptr<Ui::FlatLabel>(
		box, QString(), st::boxLabel));
	const auto updateWarning = [=](const Ruleset &ruleset) {
		auto skipped = ruleset.inactive;
		skipped.insert(ruleset.limited.begin(), ruleset.limited.end());
		auto numbers = QStringList();
		for (const auto number : skipped) {
			numbers.push_back(QString::number(number));
		}
		warning->setText(numbers.isEmpty() ? QString() : tr::lng_entiny_regex_limits(
			tr::now, lt_lines, numbers.join(u", "_q)));
		warning->setVisible(!numbers.isEmpty());
	};
	if (i != entries.end()) {
		updateWarning(i->second);
	} else {
		warning->hide();
	}
	input->changes() | rpl::on_next([=] {
		updateWarning(Compile(input->getLastText()));
	}, input->lifetime());
	box->addButton(tr::lng_settings_save(), [=] {
		auto ruleset = Compile(input->getLastText());
		const auto key = peer ? kPeerPrefix + QString::number(peer.value, 16) : kKey;
		auto &entries = Vault::ForSession<Store>(session).entries;
		if (ruleset.lines.trimmed().isEmpty()) {
			Vault::Remove(session->local(), key);
			entries.erase(peer);
		} else {
			Vault::Write(session->local(), key, ruleset.lines.toUtf8());
			entries.insert_or_assign(peer, std::move(ruleset));
		}
		if (peer) {
			RefreshChat(session, peer);
		}
		box->closeBox();
	});
	box->addButton(tr::lng_cancel(), [=] { box->closeBox(); });
}

void PatternsBox(
		not_null<Ui::GenericBox*> box,
		not_null<Main::Session*> session) {
	RulesBox(box, session, PeerId());
}

void AddRulesAction(
		not_null<Window::SessionController*> controller,
		PeerData *peer,
		const Ui::Menu::MenuCallback &add) {
	if (peer && Config::RegexClean.current()) {
		add(tr::lng_entiny_chat_regex_rules(tr::now), [=] {
			controller->show(Box(RulesBox, &controller->session(), peer->id));
		}, &st::menuIconEdit);
	}
}

void SaveLines(
		not_null<Main::Session*> session,
		PeerId peer,
		QString lines,
		PeerId refreshPeer) {
	auto ruleset = Compile(std::move(lines));
	const auto key = peer ? kPeerPrefix + QString::number(peer.value, 16) : kKey;
	auto &entries = Vault::ForSession<Store>(session).entries;
	if (ruleset.lines.trimmed().isEmpty()) {
		Vault::Remove(session->local(), key);
		entries.erase(peer);
	} else {
		Vault::Write(session->local(), key, ruleset.lines.toUtf8());
		entries.insert_or_assign(peer, std::move(ruleset));
	}
	if (refreshPeer) {
		RefreshChat(session, refreshPeer);
	} else if (peer) {
		RefreshChat(session, peer);
	}
}

[[nodiscard]] QString CurrentLines(
		not_null<Main::Session*> session,
		PeerId peer) {
	auto &entries = Vault::ForSession<Store>(session).entries;
	const auto i = entries.find(peer);
	return (i != entries.end()) ? i->second.lines : QString();
}

[[nodiscard]] QStringList RuleLines(const QString &lines) {
	auto result = QStringList();
	for (const auto &line : lines.split(u'\n')) {
		if (!line.trimmed().isEmpty()) {
			result.push_back(line);
		}
	}
	return result;
}

bool AppendNewRule(
		not_null<Window::SessionController*> controller,
		PeerId target,
		PeerId refreshPeer,
		const QString &escaped) {
	auto lines = CurrentLines(&controller->session(), target);
	if (RuleLines(lines).size() >= kMaxPatterns) {
		controller->showToast(tr::lng_entiny_regex_rule_limit(tr::now));
		return false;
	}
	if (!lines.isEmpty() && !lines.endsWith(u'\n')) {
		lines += u'\n';
	}
	lines += escaped;
	SaveLines(&controller->session(), target, std::move(lines), refreshPeer);
	controller->showToast(tr::lng_entiny_regex_rule_added(tr::now));
	return true;
}

void AppendToExisting(
		not_null<Window::SessionController*> controller,
		PeerId peer,
		PeerId target,
		int index,
		const QString &escaped) {
	auto lines = RuleLines(CurrentLines(&controller->session(), target));
	if (index < 0 || index >= lines.size()) {
		return;
	}
	lines[index] += u"|"_q + escaped;
	SaveLines(
		&controller->session(),
		target,
		lines.join(u'\n'),
		peer);
	controller->showToast(tr::lng_entiny_regex_rule_appended(tr::now));
}

void PickExistingRule(
		not_null<Window::SessionController*> controller,
		PeerId peer,
		const QString &escaped) {
	struct Candidate {
		PeerId target;
		int index = 0;
		QString label;
	};
	auto candidates = std::vector<Candidate>();
	const auto collect = [&](PeerId target, const QString &prefix) {
		const auto lines = RuleLines(CurrentLines(&controller->session(), target));
		for (auto i = 0; i != lines.size(); ++i) {
			candidates.push_back({
				target,
				i,
				prefix + lines[i].left(80),
			});
		}
	};
	if (peer) {
		collect(peer, tr::lng_entiny_chat_regex_rules(tr::now) + u": "_q);
	}
	collect(PeerId(), tr::lng_entiny_regex_pattern(tr::now) + u": "_q);
	if (candidates.empty()) {
		return;
	}
	controller->show(Box([=](not_null<Ui::GenericBox*> box) {
		auto labels = box->lifetime().make_state<std::vector<QString>>();
		labels->reserve(candidates.size());
		for (const auto &candidate : candidates) {
			labels->push_back(candidate.label);
		}
		SingleChoiceBox(box, {
			.title = tr::lng_entiny_regex_add_to_existing(),
			.options = *labels,
			.callback = [=](int chosen) {
				if (chosen >= 0 && chosen < int(candidates.size())) {
					const auto &candidate = candidates[chosen];
					AppendToExisting(
						controller,
						peer,
						candidate.target,
						candidate.index,
						escaped);
				}
			},
		});
	}));
}

void FromSelectedBox(
		not_null<Ui::GenericBox*> box,
		not_null<Window::SessionController*> controller,
		PeerId peer,
		QString selected) {
	box->setTitle(tr::lng_entiny_regex_from_selected());
	box->setWidth(st::boxWideWidth);
	const auto input = box->addRow(object_ptr<Ui::InputField>(
		box,
		st::defaultInputField,
		Ui::InputField::Mode::MultiLine,
		tr::lng_entiny_regex_from_selected_hint(),
		selected));
	const auto escaped = [=] {
		return QRegularExpression::escape(input->getLastText().trimmed());
	};
	box->addButton(tr::lng_entiny_regex_new_rule(), [=] {
		const auto value = escaped();
		if (value.isEmpty()) {
			return;
		}
		if (AppendNewRule(controller, peer, peer, value)) {
			box->closeBox();
		}
	});
	if (peer) {
		box->addLeftButton(tr::lng_entiny_regex_new_rule_all(), [=] {
			const auto value = escaped();
			if (value.isEmpty()) {
				return;
			}
			if (AppendNewRule(controller, PeerId(), peer, value)) {
				box->closeBox();
			}
		});
	}
	const auto hasExisting = !RuleLines(CurrentLines(
		&controller->session(),
		PeerId())).isEmpty()
		|| (peer && !RuleLines(CurrentLines(
			&controller->session(),
			peer)).isEmpty());
	if (hasExisting) {
		box->addLeftButton(tr::lng_entiny_regex_add_to_existing(), [=] {
			const auto value = escaped();
			if (value.isEmpty()) {
				return;
			}
			box->closeBox();
			PickExistingRule(controller, peer, value);
		});
	}
	box->addButton(tr::lng_cancel(), [=] { box->closeBox(); });
}

void ShowFromSelected(
		not_null<Window::SessionController*> controller,
		PeerData *peer,
		QString selected) {
	selected = selected.trimmed();
	if (!Config::RegexClean.current() || selected.isEmpty()) {
		return;
	}
	controller->show(Box(
		FromSelectedBox,
		controller,
		peer ? peer->id : PeerId(),
		std::move(selected)));
}

}
