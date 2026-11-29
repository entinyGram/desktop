#pragma once

#include "window/window_peer_menu.h"

class PeerData;
class UserData;

namespace Entiny::ContactChanges {

enum class Field : uchar {
	FirstName,
	LastName,
	Username,
	Bio,
	Photo,
};

struct Info {
	QString phoneCountry;
	int registrationDate = 0;
	TimeId nameChangeDate = 0;
	TimeId photoChangeDate = 0;

	friend bool operator==(const Info &, const Info &) = default;
};

void Record(
	not_null<UserData*> user,
	Field field,
	const QString &before,
	const QString &after);
void RememberInfo(not_null<PeerData*> peer, Info incoming);
[[nodiscard]] Info SavedInfo(const PeerData &peer);
void AddAction(
	not_null<Window::SessionController*> controller,
	PeerData *peer,
	const Window::PeerMenuCallback &add);

}
