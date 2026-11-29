#include "entiny/reactions/entiny_local_reactions.h"

#include "data/data_session.h"
#include "entiny/config/entiny_config.h"
#include "entiny/vault/entiny_vault_file.h"
#include "history/history.h"
#include "history/history_item.h"
#include "main/main_app_config.h"

#include <map>

namespace Entiny::LocalReactions {
namespace {

using List = std::vector<Data::ReactionId>;
constexpr auto kSchema = quint32(1);
constexpr auto kMaxPerMessage = 32;

struct Store final {
	explicit Store(not_null<Main::Session*> session)
	: file(session, u"local_reactions"_q, [this](QDataStream &stream) {
		stream << kSchema;
		for (const auto &[id, reactions] : entries) {
			stream << SerializePeerId(id.peer) << qint64(id.msg.bare)
				<< quint32(reactions.size());
			for (const auto &reaction : reactions) {
				stream << Data::ReactionEntityData(reaction);
			}
		}
	}) {
		auto stream = QDataStream(file.read());
		stream.setVersion(QDataStream::Qt_5_1);
		auto schema = quint32();
		stream >> schema;
		if (schema == kSchema) {
			while (!stream.atEnd()) {
				auto peer = quint64();
				auto msg = qint64();
				auto count = quint32();
				stream >> peer >> msg >> count;
				if (!peer || !IsServerMsgId(MsgId(msg))
					|| !count || count > kMaxPerMessage) {
					break;
				}
				auto list = List();
				for (auto i = quint32(); i != count; ++i) {
					auto data = QString();
					stream >> data;
					auto id = Data::ReactionFromEntityData(data);
					if (id && !id.paid() && !ranges::contains(list, id)) {
						list.push_back(std::move(id));
					}
				}
				if (stream.status() != QDataStream::Ok) {
					break;
				}
				if (!list.empty()) {
					entries.emplace(
						FullMsgId(DeserializePeerId(peer), MsgId(msg)),
						std::move(list));
				}
			}
		}
		Config::LocalReactions.changes() | rpl::on_next([this, session] {
			auto &data = session->data();
			for (const auto &[id, reactions] : entries) {
				if (const auto item = data.message(id)) {
					data.notifyItemDataChange(item);
				}
			}
		}, lifetime);
	}

	void save() {
		file.save();
	}

	std::map<FullMsgId, List> entries;
	Vault::File file;
	rpl::lifetime lifetime;
};

bool Enabled(const HistoryItem &item) {
	return Config::LocalReactions.current()
		&& item.isRegular()
		&& !item.reactionsAreTags()
		&& !item.entinyDeleted
		&& IsServerMsgId(item.id);
}

Store &For(const HistoryItem &item) {
	return Vault::ForSession<Store>(&item.history()->session());
}

const List *Extra(const HistoryItem &item) {
	if (!Enabled(item)) {
		return nullptr;
	}
	const auto &entries = For(item).entries;
	const auto i = entries.find(item.fullId());
	return (i == end(entries)) ? nullptr : &i->second;
}

}

void KeepDisplaced(
		not_null<HistoryItem*> item,
		const Data::ReactionId &id,
		int serverLimit) {
	if (!Enabled(*item)) {
		return;
	}
	const auto ceiling = item->history()->session().appConfig().get<int>(
		"reactions_user_max_premium", 3);
	const auto extra = std::clamp(ceiling - serverLimit, 0, kMaxPerMessage);
	if (!extra) {
		return;
	}
	auto &store = For(*item);
	auto &list = store.entries[item->fullId()];
	std::erase(list, id);
	list.push_back(id);
	if (int(list.size()) > extra) {
		list.erase(begin(list), end(list) - extra);
	}
	store.file.changed();
}

bool Remove(not_null<HistoryItem*> item, const Data::ReactionId &id) {
	if (!Enabled(*item)) {
		return false;
	}
	auto &store = For(*item);
	const auto i = store.entries.find(item->fullId());
	if (i == end(store.entries) || !std::erase(i->second, id)) {
		return false;
	}
	if (i->second.empty()) {
		store.entries.erase(i);
	}
	store.file.changed();
	return true;
}

Data::ReactionId TakeNewest(
		not_null<HistoryItem*> item,
		const std::vector<Data::ReactionId> &cloud) {
	if (const auto list = Extra(*item)) {
		for (auto i = list->rbegin(); i != list->rend(); ++i) {
			if (!ranges::contains(cloud, *i)) {
				auto chosen = *i;
				(void)Remove(item, chosen);
				return chosen;
			}
		}
	}
	return {};
}

void Merge(
		const HistoryItem &item,
		std::vector<Data::MessageReaction> &reactions) {
	if (const auto list = Extra(item)) {
		for (const auto &id : *list) {
			const auto i = ranges::find(reactions, id, &Data::MessageReaction::id);
			if (i == end(reactions)) {
				reactions.push_back({ .id = id, .count = 1, .my = true });
			} else if (!i->my) {
				i->my = true;
				++i->count;
			}
		}
	}
}

void Merge(const HistoryItem &item, std::vector<Data::ReactionId> &chosen) {
	if (const auto list = Extra(item)) {
		for (const auto &id : *list) {
			if (!ranges::contains(chosen, id)) {
				chosen.push_back(id);
			}
		}
	}
}

}
