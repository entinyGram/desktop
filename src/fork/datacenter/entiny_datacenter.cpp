#include "entiny/datacenter/entiny_datacenter.h"

#include "data/data_peer.h"
#include "entiny/config/entiny_config.h"
#include "ui/image/image_location.h"

namespace Entiny::Datacenter {

int ShownId(not_null<PeerData*> peer) {
	if (!Config::ShowDatacenter.current()) {
		return 0;
	}
	const auto location = peer->userpicLocation();
	const auto file = std::get_if<StorageFileLocation>(&location.file().data);
	return file ? file->dcId() : 0;
}

} // namespace Entiny::Datacenter
