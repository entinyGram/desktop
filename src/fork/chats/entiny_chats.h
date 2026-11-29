#pragma once

#include "base/basic_types.h"
#include "ui/text/text_entity.h"

#include <QtCore/QString>
#include <QtCore/QTime>

class Painter;
class PhotoData;
class QRect;

namespace Ui::Text {
class CustomEmojiHelper;
}

namespace Entiny::Chats {

[[nodiscard]] QString FormatTime(QTime time);
[[nodiscard]] QString FormatCount(int64 count);
[[nodiscard]] TextWithEntities CompactEditMark(Ui::Text::CustomEmojiHelper &helper);
void DrawMediaSize(Painter &p, const QRect &geometry, const PhotoData *photo);
[[nodiscard]] TextWithEntities WithForwardTime(
	TextWithEntities header,
	TimeId original,
	TimeId shown);
[[nodiscard]] bool SkipsLinkConfirmation();
[[nodiscard]] bool HidesGreetingSticker();
[[nodiscard]] bool DisablesLinkPreviews();

} // namespace Entiny::Chats
