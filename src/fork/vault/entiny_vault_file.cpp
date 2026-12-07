#include "entiny/vault/entiny_vault_file.h"

#include "entiny/vault/entiny_vault.h"
#include "storage/storage_account.h"

namespace Entiny::Vault {
namespace {

constexpr auto kSaveDelay = 5 * crl::time(1000);
constexpr auto kMaxEntities = quint32(10'000);

} // namespace

File::File(
	not_null<::Main::Session*> session,
	QString name,
	Fn<void(QDataStream&)> write)
: _local(session->local())
, _name(std::move(name))
, _write(std::move(write))
, _timer([=] { save(); }) {
}

QByteArray File::read() const {
	return Read(_local, _name);
}

std::optional<QByteArray> File::readChecked() const {
	return ReadChecked(_local, _name);
}

void File::changed() {
	_changed = true;
	if (!_timer.isActive()) {
		_timer.callOnce(kSaveDelay);
	}
}

void File::save() {
	_timer.cancel();
	if (!_changed) {
		return;
	}
	_changed = false;
	auto bytes = QByteArray();
	{
		auto stream = QDataStream(&bytes, QIODevice::WriteOnly);
		stream.setVersion(QDataStream::Qt_5_1);
		_write(stream);
	}
	Write(_local, _name, bytes);
}

void File::clear(bool queued) {
	_timer.cancel();
	_changed = false;
	if (queued) {
		RemoveFilesLater(_local, { _name });
	} else {
		Remove(_local, _name);
	}
}

void WriteText(QDataStream &stream, const TextWithEntities &text) {
	stream << text.text << quint32(text.entities.size());
	for (const auto &entity : text.entities) {
		stream
			<< qint32(entity.type())
			<< qint32(entity.offset())
			<< qint32(entity.length())
			<< entity.data();
	}
}

TextWithEntities ReadText(QDataStream &stream) {
	auto result = TextWithEntities();
	auto count = quint32();
	stream >> result.text >> count;
	if (count > kMaxEntities) {
		stream.setStatus(QDataStream::ReadCorruptData);
		return {};
	}
	for (auto i = quint32(); i != count; ++i) {
		auto type = qint32();
		auto offset = qint32();
		auto length = qint32();
		auto data = QString();
		stream >> type >> offset >> length >> data;
		if (stream.status() != QDataStream::Ok) {
			return {};
		}
		result.entities.push_back(EntityInText(
			static_cast<EntityType>(type),
			offset,
			length,
			data));
	}
	return result;
}

} // namespace Entiny::Vault
