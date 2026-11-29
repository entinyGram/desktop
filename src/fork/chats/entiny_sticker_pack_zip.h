#pragma once

#include "base/flat_map.h"
#include "ui/emoji_config.h"

#include <QtCore/QString>
#include <QtCore/QVector>

#include <memory>

class DocumentData;
class QWidget;

namespace ChatHelpers {
class Show;
} // namespace ChatHelpers

namespace Entiny::Chats {

void SaveStickerPackZip(
	QWidget *parent,
	std::shared_ptr<ChatHelpers::Show> show,
	QString title,
	QString shortName,
	uint64 setId,
	uint64 accessHash,
	const QVector<DocumentData*> &documents,
	const base::flat_map<EmojiPtr, QVector<DocumentData*>> &byEmoji);

} // namespace Entiny::Chats
