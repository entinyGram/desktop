#include "entiny/seen/entiny_last_seen.h"

#include "base/unixtime.h"
#include "data/data_user.h"
#include "entiny/config/entiny_config.h"
#include "entiny/vault/entiny_vault_file.h"

namespace Entiny::Seen {
namespace {

constexpr auto kVersion = quint32(1);
constexpr auto kStep = TimeId(60);

class Store final {
public:
	explicit Store(not_null<::Main::Session*> session);

	[[nodiscard]] TimeId find(uint64 id) const;
	void remember(uint64 id, TimeId when);
	void save();

private:
	void load();

	base::flat_map<uint64, TimeId> _seen;
	::Entiny::Vault::File _file;

};

Store::Store(not_null<::Main::Session*> session)
: _file(session, u"seen"_q, [=](QDataStream &stream) {
	stream << kVersion << quint32(_seen.size());
	for (const auto &[id, when] : _seen) {
		stream << quint64(id) << qint32(when);
	}
}) {
	load();
}

TimeId Store::find(uint64 id) const {
	const auto i = _seen.find(id);
	return (i != end(_seen)) ? i->second : TimeId();
}

void Store::remember(uint64 id, TimeId when) {
	auto &value = _seen[id];
	if (when >= value + kStep) {
		value = when;
		_file.changed();
	}
}

void Store::save() {
	_file.save();
}

void Store::load() {
	const auto bytes = _file.read();
	if (bytes.isEmpty()) {
		return;
	}
	auto stream = QDataStream(bytes);
	stream.setVersion(QDataStream::Qt_5_1);
	auto version = quint32();
	auto count = quint32();
	stream >> version >> count;
	if (version != kVersion) {
		return;
	}
	for (auto i = quint32(); i != count; ++i) {
		auto id = quint64();
		auto when = qint32();
		stream >> id >> when;
		if (stream.status() != QDataStream::Ok) {
			return;
		}
		_seen.emplace(id, when);
	}
}

[[nodiscard]] bool Tracked(not_null<UserData*> user) {
	return Config::RememberLastSeen.current()
		&& !user->isSelf()
		&& !user->isBot()
		&& !user->isServiceUser();
}

[[nodiscard]] Store &For(not_null<UserData*> user) {
	return ::Entiny::Vault::ForSession<Store>(&user->session());
}

} // namespace

void Remember(not_null<UserData*> user, ::Data::LastseenStatus status) {
	const auto till = status.onlineTill();
	if (till && Tracked(user)) {
		For(user).remember(
			user->id.value,
			std::min(till, base::unixtime::now()));
	}
}

::Data::LastseenStatus Shown(not_null<UserData*> user) {
	const auto status = user->lastseen();
	if (status.onlineTill() || !Tracked(user)) {
		return status;
	}
	const auto when = For(user).find(user->id.value);
	return when
		? ::Data::LastseenStatus::OnlineTill(when)
		: status;
}

} // namespace Entiny::Seen
