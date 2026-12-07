#pragma once

#include "data/stickers/data_stickers_set.h"

namespace Main {
class Session;
}

namespace Entiny::SavedGifs {

[[nodiscard]] Data::SavedGifs Displayed(
	not_null<Main::Session*> session,
	const Data::SavedGifs &cloud);
void Keep(not_null<Main::Session*> session, const Data::SavedGifs &documents);
void Forget(not_null<Main::Session*> session, not_null<DocumentData*> document);

} // namespace Entiny::SavedGifs

namespace Entiny::FavoriteStickers {

[[nodiscard]] bool Contains(not_null<const DocumentData*> document);
[[nodiscard]] Data::StickersPack Displayed(
	not_null<Main::Session*> session,
	const Data::StickersPack &cloud);
[[nodiscard]] bool TryToggle(not_null<DocumentData*> document, bool faved);

} // namespace Entiny::FavoriteStickers
