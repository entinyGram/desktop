#include "entiny/gifts/entiny_gifts.h"

#include "data/data_media_types.h"
#include "entiny/config/entiny_config.h"
#include "history/history_item.h"

namespace Entiny::Gifts {

bool HidesServiceMessage(not_null<const HistoryItem*> item) {
	static const auto Enabled = Config::HideGiftMessages.current();
	if (!Enabled || !item->isService()) {
		return false;
	}
	const auto media = item->media();
	const auto gift = media ? media->gift() : nullptr;
	if (!gift) {
		return false;
	}
	switch (gift->type) {
	case Data::GiftType::Premium:
	case Data::GiftType::Credits:
	case Data::GiftType::Ton:
	case Data::GiftType::StarGift:
	case Data::GiftType::GiftOffer:
		return true;
	default:
		break;
	}
	return false;
}

} // namespace Entiny::Gifts
