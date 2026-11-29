#include "entiny/stickers/entiny_saved_gifs.h"

#include "core/version.h"
#include "data/data_document.h"
#include "entiny/config/entiny_config.h"
#include "entiny/vault/entiny_vault_file.h"
#include "storage/serialize_document.h"

#include <QtCore/QSet>

namespace Entiny::SavedGifs {
namespace {

constexpr auto kSchema = quint32(1);
constexpr auto kMaxGifs = quint32(100'000);

struct Store final {
	explicit Store(not_null<Main::Session*> session)
	: file(session, u"saved_gifs"_q, [this](QDataStream &stream) {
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
		if (schema != kSchema || version <= 0 || count > kMaxGifs) {
			return;
		}
		for (auto i = quint32(); i != count; ++i) {
			const auto document = Serialize::Document::readFromStream(
				session, version, stream);
			if (stream.status() != QDataStream::Ok) {
				break;
			}
			if (document && document->isGifv() && !documents.contains(document)) {
				documents.push_back(document);
			}
		}
	}

	void save() {
		file.save();
	}

	Data::SavedGifs documents;
	Vault::File file;
};

}

Data::SavedGifs Displayed(
		not_null<Main::Session*> session,
		const Data::SavedGifs &cloud) {
	if (!Config::UnlimitedFavoriteStickers.current()) {
		return cloud;
	}
	const auto &local = Vault::ForSession<Store>(session).documents;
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
	auto &store = Vault::ForSession<Store>(session);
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
	auto &store = Vault::ForSession<Store>(session);
	if (store.documents.removeAll(document)) {
		store.file.changed();
	}
}

}
