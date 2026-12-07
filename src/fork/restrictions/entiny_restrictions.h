#pragma once

#include <QtCore/QByteArray>
#include <QtCore/QString>

class HistoryItem;
class PeerData;

namespace Entiny::Restrictions {

[[nodiscard]] bool CopyBypassed();
[[nodiscard]] bool ScreenshotsAllowed();
[[nodiscard]] bool AllowsCopy(const PeerData *peer);
[[nodiscard]] bool IsCopyRestricted(const HistoryItem *item);
[[nodiscard]] bool ForbidsCopy(const HistoryItem *item);
[[nodiscard]] bool KeepsViewOnce(const HistoryItem *item);
void AutoSaveOneTimeCopy(const HistoryItem *item);
inline constexpr auto kMaxViewOnceResendBytes = 32 * 1024 * 1024;
struct ViewOnceCopy {
	QString path;
	qint64 size = 0;
	qint64 modified = 0;
	QByteArray sha256;

	[[nodiscard]] bool isEmpty() const { return path.isEmpty(); }
};
[[nodiscard]] ViewOnceCopy SavedOneTimeCopy(const HistoryItem *item);

} // namespace Entiny::Restrictions
