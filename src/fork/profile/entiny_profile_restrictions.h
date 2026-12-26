#pragma once

#include "ui/text/text_entity.h"

#include <rpl/producer.h>

class UserData;

namespace Entiny::ProfileRestrictions {

[[nodiscard]] QString Text(not_null<UserData*> user);
[[nodiscard]] rpl::producer<TextWithEntities> Value(not_null<UserData*> user);

} // namespace Entiny::ProfileRestrictions
