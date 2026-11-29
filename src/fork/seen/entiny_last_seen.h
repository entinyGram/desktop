#pragma once

#include "base/basic_types.h"
#include "data/data_lastseen_status.h"

class UserData;

namespace Entiny::Seen {

void Remember(not_null<UserData*> user, ::Data::LastseenStatus status);
[[nodiscard]] ::Data::LastseenStatus Shown(not_null<UserData*> user);

} // namespace Entiny::Seen
