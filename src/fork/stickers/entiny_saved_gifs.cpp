#include "entiny/stickers/entiny_saved_gifs.h"

#include "core/version.h"
#include "data/data_document.h"
#include "data/data_premium_limits.h"
#include "data/data_session.h"
#include "data/stickers/data_stickers.h"
#include "entiny/config/entiny_config.h"
#include "entiny/vault/entiny_vault_file.h"
#include "storage/serialize_document.h"

#include <QtCore/QSet>

#include <algorithm>

namespace Entiny {
namespace {

constexpr auto kSchema = quint32(1);
constexpr auto kMaxGifs = quint32(100'000);
constexpr auto kMaxStickers = quint32(2000);

template <bool Gifs>
struct Store final {
	explicit Store(not_null<Main::Session*> session)
	: file(session, Gifs ? u"saved_gifs"_q : u"local_faved_stickers"_q,
		[this](QDataStream &stream) {
		stream << kSchema << qint32(AppVersion) << quint32(documents.size());
		for (const auto document : documents) {
			Serialize::Document::writeToStream(stream, document);
		}
	}) {
		auto stream = QDataStream(file.read());
		stream.setVersion(QDataStream::Qt_5_1);
		auto schema = quint32();
		auto version = qint32();
		auto count = quint32();
		stream >> schema >> version >> count;
		if (schema != kSchema || version <= 0 || count > (Gifs ? kMaxGifs : kMaxStickers)) {
			return;
		}
		for (auto i = quint32(); i != count; ++i) {
			const auto document = Serialize::Document::readFromStream(
				session, version, stream);
			if (stream.status() != QDataStream::Ok) {
				break;
			}
			if (document && (Gifs ? document->isGifv() : bool(document->sticker()))
				&& !documents.contains(document)) {
				documents.push_back(document);
			}
		}
	}

	void save() {
		file.save();
	}

	Data::StickersPack documents;
	Vault::File file;
};

} // namespace

namespace SavedGifs {

Data::SavedGifs Displayed(
		not_null<Main::Session*> session,
		const Data::SavedGifs &cloud) {
	if (!Config::UnlimitedFavoriteStickers.current()) {
		return cloud;
	}
	const auto &local = Vault::ForSession<Store<true>>(session).documents;
	auto result = cloud;
	auto ids = QSet<DocumentId>();
	for (const auto document : cloud) {
		ids.insert(document->id);
	}
	for (const auto document : local) {
		if (!ids.contains(document->id)) {
			result.push_back(document);
			ids.insert(document->id);
		}
	}
	return result;
}

void Keep(not_null<Main::Session*> session, const Data::SavedGifs &documents) {
	if (!Config::UnlimitedFavoriteStickers.current()) {
		return;
	}
	auto &store = Vault::ForSession<Store<true>>(session);
	auto known = QSet<DocumentId>();
	for (const auto document : store.documents) {
		known.insert(document->id);
	}
	for (const auto document : documents) {
		if (!known.contains(document->id) && store.documents.size() < int(kMaxGifs)) {
			known.insert(document->id);
			store.documents.push_back(document);
			store.file.changed();
		}
	}
}

void Forget(
		not_null<Main::Session*> session,
		not_null<DocumentData*> document) {
	if (!Config::UnlimitedFavoriteStickers.current()) {
		return;
	}
	auto &store = Vault::ForSession<Store<true>>(session);
	if (store.documents.removeAll(document)) {
		store.file.changed();
	}
}

} // namespace SavedGifs

namespace FavoriteStickers {

bool Contains(not_null<const DocumentData*> document) {
	return Config::UnlimitedFavoriteStickers.current()
		&& std::ranges::any_of(
			Vault::ForSession<Store<false>>(&document->session()).documents,
			[&](const auto local) { return local == document.get(); });
}

Data::StickersPack Displayed(
		not_null<Main::Session*> session,
		const Data::StickersPack &cloud) {
	if (!Config::UnlimitedFavoriteStickers.current()) {
		return cloud;
	}
	const auto &local = Vault::ForSession<Store<false>>(session).documents;
	auto result = cloud;
	for (const auto document : local) {
		if (!result.contains(document)) {
			result.push_back(document);
		}
	}
	return result;
}

bool TryToggle(not_null<DocumentData*> document, bool faved) {
	if (!Config::UnlimitedFavoriteStickers.current()) {
		return false;
	}
	const auto session = &document->session();
	auto &stickers = document->owner().stickers();
	const auto &sets = stickers.sets();
	const auto set = sets.find(Data::Stickers::FavedSetId);
	const auto inCloud = set != sets.end() && set->second->stickers.contains(document);
	auto &store = Vault::ForSession<Store<false>>(session);
	if (!faved) {
		if (store.documents.removeAll(document)) {
			store.file.changed();
			stickers.notifyUpdated(Data::StickersType::Stickers);
			return !inCloud;
		}
		return false;
	}
	const auto cloudCount = (set == sets.end()) ? 0 : set->second->stickers.size();
	if (inCloud
		|| (stickers.entinyFavedCloudLoaded()
			&& !store.documents.contains(document)
			&& cloudCount < Data::PremiumLimits(session).stickersFavedCurrent())) {
		return false;
	}
	if (!store.documents.contains(document)) {
		if (store.documents.size() >= kMaxStickers) {
			store.documents.removeLast();
		}
		store.documents.push_front(document);
		store.file.changed();
		stickers.notifyUpdated(Data::StickersType::Stickers);
	}
	return true;
}

} // namespace FavoriteStickers
} // namespace Entiny
