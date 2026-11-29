#pragma once

#include "data/data_message_reaction_id.h"

class HistoryItem;

namespace Entiny::LocalReactions {

void KeepDisplaced(
	not_null<HistoryItem*> item,
	const Data::ReactionId &id,
	int serverLimit);
[[nodiscard]] bool Remove(not_null<HistoryItem*> item, const Data::ReactionId &id);
[[nodiscard]] Data::ReactionId TakeNewest(
	not_null<HistoryItem*> item,
	const std::vector<Data::ReactionId> &cloud);
void Merge(
	const HistoryItem &item,
	std::vector<Data::MessageReaction> &reactions);
void Merge(
	const HistoryItem &item,
	std::vector<Data::ReactionId> &chosen);

}
