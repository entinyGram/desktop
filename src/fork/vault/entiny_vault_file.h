#pragma once

#include "base/timer.h"
#include "main/main_session.h"
#include "ui/text/text_entity.h"

#include <QtCore/QDataStream>

#include <optional>

namespace Storage {
class Account;
} // namespace Storage

namespace Entiny::Vault {

class File final {
public:
	File(
		not_null<::Main::Session*> session,
		QString name,
		Fn<void(QDataStream&)> write);

	[[nodiscard]] QByteArray read() const;
	[[nodiscard]] std::optional<QByteArray> readChecked() const;
	void changed();
	void save();
	void clear(bool queued = false);

private:
	const ::Storage::Account &_local;
	const QString _name;
	const Fn<void(QDataStream&)> _write;
	base::Timer _timer;
	bool _changed = false;

};

void WriteText(QDataStream &stream, const TextWithEntities &text);
[[nodiscard]] TextWithEntities ReadText(QDataStream &stream);

template <typename Store>
[[nodiscard]] auto &SessionStores() {
	static auto stores = base::flat_map<
		not_null<::Main::Session*>,
		std::unique_ptr<Store>>();
	return stores;
}

template <typename Store>
[[nodiscard]] Store *FindForSession(not_null<::Main::Session*> session) {
	const auto &stores = SessionStores<Store>();
	const auto i = stores.find(session);
	return (i == end(stores)) ? nullptr : i->second.get();
}

template <typename Store>
[[nodiscard]] Store &ForSession(not_null<::Main::Session*> session) {
	Expects(session->entinyReady());

	auto &stores = SessionStores<Store>();
	auto i = stores.find(session);
	if (i == end(stores)) {
		i = stores.emplace(session, std::make_unique<Store>(session)).first;
		session->lifetime().add([=] {
			auto &stores = SessionStores<Store>();
			const auto i = stores.find(session);
			if (i != end(stores)) {
				i->second->save();
				stores.erase(i);
			}
		});
	}
	return *i->second;
}

} // namespace Entiny::Vault
