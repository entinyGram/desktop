#pragma once

#include <rpl/producer.h>

namespace Dialogs::TopBarSuggestions {
enum class Priority : int;
} // namespace Dialogs::TopBarSuggestions

namespace Entiny {

[[nodiscard]] bool HidesSettingsPremium();
[[nodiscard]] bool HidesSettingsHelp();
[[nodiscard]] bool HidesSuggestion(
	Dialogs::TopBarSuggestions::Priority priority);
[[nodiscard]] rpl::producer<> HiddenSuggestionsChanges();

} // namespace Entiny
