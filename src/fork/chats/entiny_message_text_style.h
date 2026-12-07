#pragma once

#include "entiny/config/entiny_config.h"
#include "styles/style_widgets.h"
#include "styles/style_chat.h"
#include "ui/style/style_core_scale.h"

#include <map>
#include <tuple>

namespace Entiny::Chats {

[[nodiscard]] inline const style::TextStyle &MessageTextStyle() {
	const auto offset = Config::StartupChatTextSize();
	if (!offset) {
		return st::messageTextStyle;
	}
	static const auto resized = [offset] {
		auto result = st::messageTextStyle;
		const auto font = result.font;
		result.font = style::font(
			font->size() + style::ConvertScale(offset),
			font->flags(),
			font->family());
		return result;
	}();
	return resized;
}

[[nodiscard]] inline const style::InputField &ComposeFieldStyle(
		const style::InputField &original) {
	if (!Config::MatchComposerTextSize.current() || !Config::StartupChatTextSize()) {
		return original;
	}
	const auto adjustment = style::ConvertScale(Config::StartupChatTextSize());
	const auto size = original.style.font->size();
	static auto styles = std::map<std::tuple<const style::InputField*, int, int>, style::InputField>();
	const auto [i, inserted] = styles.try_emplace(
		std::tuple(&original, size, adjustment), original);
	if (inserted) {
		const auto font = original.style.font;
		i->second.style.font = style::font(
			size + adjustment,
			font->flags(),
			font->family());
	}
	return i->second;
}

} // namespace Entiny::Chats
