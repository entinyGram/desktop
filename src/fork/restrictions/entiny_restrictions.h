#pragma once

class HistoryItem;
class PeerData;

namespace Entiny::Restrictions {

[[nodiscard]] bool CopyBypassed();
[[nodiscard]] bool ScreenshotsAllowed();
[[nodiscard]] bool AllowsCopy(const PeerData *peer);
[[nodiscard]] bool ForbidsCopy(const HistoryItem *item);
[[nodiscard]] bool KeepsViewOnce(const HistoryItem *item);
void AutoSaveOneTimeCopy(const HistoryItem *item);

} // namespace Entiny::Restrictions
