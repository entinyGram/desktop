#pragma once

#include <rpl/producer.h>
#include <rpl/variable.h>

#include <QtCore/QJsonArray>

namespace Entiny {

class Toggle final {
public:
	explicit Toggle(const char *key, bool defaultValue = false);

	[[nodiscard]] bool current() const;
	[[nodiscard]] rpl::producer<bool> value() const;
	[[nodiscard]] rpl::producer<> changes() const;
	void set(bool value);

private:
	void load() const;

	const char * const _key;
	const bool _default;
	mutable rpl::variable<bool> _value;
	mutable bool _loaded = false;

};

struct DeviceInfo {
	QString model;
	QString system;
	QString version;
};

[[nodiscard]] DeviceInfo StoredDeviceInfo();
void StoreDeviceInfo(const DeviceInfo &info);

[[nodiscard]] QJsonArray StoredList(const QString &key);
void StoreList(const QString &key, const QJsonArray &list);

namespace Config {

extern Toggle MergeMessages;
extern Toggle CleanMediaMetadata;
extern Toggle AnonymousFileNames;
extern Toggle SendPhotoAsSticker;

extern Toggle ContactPresenceLog;

extern Toggle KeepRemovedChatMedia;

extern Toggle HideGhostHeaderIndicator;

extern Toggle GhostChatIndicators;

extern Toggle MenuClearCache;

extern Toggle ObserveReadTimes;
extern Toggle NotifyOnRead;
extern Toggle ReadNotifications;
extern Toggle GroupReadNotifications;
extern Toggle ReadNotificationsPicked;

extern Toggle MatchComposerTextSize;

extern Toggle DisableRoundMirror;
extern Toggle GalleryRoundVideo;
extern Toggle RoundVideo512p;

enum class ChatCalendar {
	Telegram = 0,
	Persian = 1,
	IslamicCivil = 2,
};

[[nodiscard]] ChatCalendar SelectedChatCalendar();
void SetChatCalendar(ChatCalendar calendar);
void ReadStartupChatCalendar();
[[nodiscard]] ChatCalendar StartupChatCalendar();

void ReadStartupChatTextSize();
void ReadStartupSmallGifs();
void ReadStartupStickerSize();
[[nodiscard]] int StartupChatTextSize();
[[nodiscard]] bool StartupSmallGifs();
[[nodiscard]] int StartupStickerSize();

extern Toggle ResendViewOnce;

extern Toggle DeviceInfoEnabled;

extern Toggle BookmarksEnabled;

extern Toggle SendLinkPreviewMedia;

extern Toggle TypingStatusSpoof;

extern Toggle MenuRestartShortcut;

extern Toggle DeveloperBadges;

extern Toggle InputActions;

extern Toggle SelectionNoQuoteButton;

extern Toggle MessageShot;

extern Toggle HideSendAs;

extern Toggle HideBlockedMessages;
extern Toggle HideBlockedSpoiler;

extern Toggle RoundedStickers;

extern Toggle HideReplyBackground;

extern Toggle ChatSnowflakes;
extern Toggle ActionBarSnowflakes;

extern Toggle SmallGifs;

extern Toggle FastFileUpload;
extern Toggle FastFileDownload;
extern Toggle DisableAnimatedAvatars;
extern Toggle SendVideo2k;
extern Toggle StrictDownloads;
extern Toggle SmartLongCaptions;
extern Toggle CallInsights;

extern Toggle VoiceEnhance;
extern Toggle VoiceEffects;

extern Toggle MusicSleepTimer;
extern Toggle StopSongAutoplayNext;
extern Toggle StopVoiceAutoplayNext;
extern Toggle DisableRoundVideoAutoplay;
extern Toggle KeepScreenOnRecording;

extern Toggle ShortMediaPosition;
extern Toggle SeekableGifs;
extern Toggle TransferProgressText;

extern Toggle HideAds;
extern Toggle HideSimilarChannels;
extern Toggle HideGiftButton;
extern Toggle HideStories;
extern Toggle HidePremiumOffers;
extern Toggle HideBirthdays;
extern Toggle HideGiftAuctions;
extern Toggle HideServerPromo;
extern Toggle HidePremiumBadge;
extern Toggle GhostMode;
extern Toggle GhostExcludeUsers;
extern Toggle GhostExcludeGroups;
extern Toggle GhostExcludeChannels;
extern Toggle GhostHideReads;
extern Toggle GhostHidePlayed;
extern Toggle GhostHideStoryViews;
extern Toggle GhostHidePostViews;
extern Toggle GhostHideTyping;
extern Toggle GhostHideOnline;
extern Toggle GhostHideSeenMentions;
extern Toggle AllowProtectedCopy;
extern Toggle AllowProtectedForward;
extern Toggle BypassGifRestrictions;
extern Toggle AllowScreenshots;
inline constexpr auto kMinMessageTimeSize = 10;
inline constexpr auto kDefaultMessageTimeSize = 13;
inline constexpr auto kMaxMessageTimeSize = 18;

[[nodiscard]] int MessageTimeSize();
[[nodiscard]] int StartupMessageTimeSize();
void SetMessageTimeSize(int size);

[[nodiscard]] int MessageTextSizeOffset();
void SetMessageTextSizeOffset(int offset);

extern Toggle ShowSeconds;
extern Toggle ExactCounts;
extern Toggle SkipLinkConfirm;
extern Toggle HideGreetingSticker;
extern Toggle NoLinkPreviews;
extern Toggle HideShareButton;
extern Toggle HideChannelBottomBar;
extern Toggle ChannelBottomDiscuss;
extern Toggle SendToDiscussWithoutJoin;
extern Toggle SendInlineWithoutVia;
extern Toggle AttachSavedMessages;
extern Toggle RichPostForwardCopy;
extern Toggle HideReactions;
extern Toggle HideReactionBadges;
extern Toggle ShowSpoilers;
extern Toggle HideChatPreview;
extern Toggle IosChatList;
extern Toggle ConfirmSendStickers;
extern Toggle ConfirmSendGifs;
extern Toggle ConfirmSendVoice;
extern Toggle GhostSilentSend;
extern Toggle GhostScheduleSend;
extern Toggle GhostLiveAnonymous;

enum class GhostLiveFallback {
	Ask = 0,
	Join = 1,
	Skip = 2,
};

[[nodiscard]] GhostLiveFallback SelectedGhostLiveFallback();
void SetGhostLiveFallback(GhostLiveFallback fallback);
extern Toggle SilentSignUp;
extern Toggle HideProxySponsor;
extern Toggle HideBusinessBotBanner;
extern Toggle HideCallRating;
extern Toggle HideGiftEntries;
extern Toggle HideAvatarGifts;
extern Toggle HideGiftsTab;
extern Toggle HideGiftMessages;
extern Toggle HideStarsRating;
extern Toggle HideProfileColors;
extern Toggle HideProfileIcons;
extern Toggle HideOnlineDots;
extern Toggle ShowDatacenter;
extern Toggle BellInChatMenu;
extern Toggle AddToFolderInChat;
extern Toggle GroupEntinyChatActions;
extern Toggle ChatMenuOrder;
extern Toggle JumpToDiscussion;
extern Toggle SaveSelectedMedia;
extern Toggle DisableSetReactions;
extern Toggle InstantReadReactions;
extern Toggle LocalHideMessage;
extern Toggle ShowMutualContacts;
extern Toggle ShowMutualContactIcon;
extern Toggle ShowMutualContactInChats;
extern Toggle MutualContactIconLeft;
extern Toggle SaveViewOnce;
extern Toggle TimedProfileMedia;
extern Toggle AvatarSkipsStories;
extern Toggle ShowRegistrationDate;
extern Toggle HideStoryEntries;
extern Toggle HideLiveButtons;
extern Toggle HideSimilarTab;
extern Toggle HidePsaPromo;
extern Toggle HidePremiumStickers;
extern Toggle HideCaptionLimitUpsell;
extern Toggle HideEmojiPremiumUpsell;
extern Toggle HideVerificationBadge;
extern Toggle PeekViewOnce;
extern Toggle AutoSaveOneTime;
extern Toggle SaveAnyStory;
extern Toggle QuoteProtected;
extern Toggle ArchiveRulesEnabled;
extern Toggle OnlySelectedDeleted;
extern Toggle OnlySelectedEdits;
extern Toggle SkipDeletedBots;
extern Toggle KeepReplyPosition;
extern Toggle MarkdownLinks;
extern Toggle KeepDeletedMessages;
extern Toggle BurnMessage;
extern Toggle KeepRemovedChats;
extern Toggle KeepArchivedMedia;
extern Toggle KeepEditHistory;
extern Toggle GhostStoryAlert;
extern Toggle GhostReadOnSend;
extern Toggle GhostMarkReadLocally;
extern Toggle StripTracking;
extern Toggle ConfirmNonMemberReaction;
extern Toggle HidePaidReactionButton;
extern Toggle HideMessageSummary;
extern Toggle HideTrendingEmoji;
extern Toggle HideTrendingStickers;
extern Toggle HideCallAction;
extern Toggle StreamerMode;
extern Toggle HideMyPhoneNumber;
extern Toggle HideOtherPhoneNumbers;
extern Toggle InstantNotifications;
extern Toggle NoCloudDrafts;
extern Toggle HideBotMenu;
extern Toggle DisableChatThemes;
extern Toggle HideFolderCounters;
extern Toggle ChatListSenderAvatar;
extern Toggle HideHashtagSuggestions;
extern Toggle HideStoriesTab;
extern Toggle FreeChatTranslation;
extern Toggle AutoTranslateAll;
extern Toggle GoogleTranslation;
[[nodiscard]] bool ExternalHttpAllowed();
void SetExternalHttpAllowed(bool allowed);
extern Toggle LocalPremium;
extern Toggle LocalCustomEmoji;
extern Toggle LocalNames;
extern Toggle SaveUserInfo;
extern Toggle SaveContactPhotos;
extern Toggle PreviewPrivateChannels;
extern Toggle LocalReactions;
extern Toggle RegexClean;
extern Toggle RegexHide;
extern Toggle TranslateOnSend;
extern Toggle InputTranslate;
extern Toggle DesktopPlugins;
extern Toggle TranslationGlossary;
extern Toggle TranslateChatControls;
extern Toggle ZalgoFilter;
extern Toggle UnlimitedFavoriteStickers;
extern Toggle ShowSensitiveMedia;
extern Toggle MessageDetails;
extern Toggle MessageCalculator;
extern Toggle PhoneCountry;
extern Toggle MessageInsights;
extern Toggle HideReactionAnimation;
extern Toggle ShowEditTime;
extern Toggle CompactEdited;
extern Toggle ShowMediaSize;
extern Toggle ForceWallet;
extern Toggle ManyAccountsWarning;
extern Toggle MultiAccount;
extern Toggle NoForwardSelectionCap;
extern Toggle SharedMediaRange;
extern Toggle NoForwardLimit;
extern Toggle ShowForwardTime;
extern Toggle HideRichEditorButton;
extern Toggle MentionSeparator;
extern Toggle MentionSeparatorBots;
extern Toggle UnlimitedPinnedChats;
extern Toggle UnlimitedFolderChats;
extern Toggle UnreadChatsFirst;
extern Toggle UnreadChatsAlphabetical;
extern Toggle ShowEditHistoryDiff;
extern Toggle HideChatTitlePhone;
extern Toggle HideChatHeaderAvatar;
extern Toggle HideBubbleTails;
extern Toggle CollapseLongMessages;
extern Toggle ForwardCommentAfter;
extern Toggle PlayVideoFiles;
extern Toggle AdvancedChatSearch;
extern Toggle SearchOnlyMatches;
extern Toggle SearchRegex;
extern Toggle SearchCaseSensitive;
extern Toggle DeeplinkInSearch;
extern Toggle KeepSearchPeerSelect;
extern Toggle MentionNameInsert;
extern Toggle PreferMediaTab;
extern Toggle RememberPollSettings;
extern Toggle WebPreviewSpoiler;
extern Toggle LinkedChannelInProfile;
extern Toggle OpenById;
extern Toggle ProfileInfoOrder;
extern Toggle CreateAsSupergroup;
extern Toggle JumpToBeginning;
extern Toggle SavedMediaDate;
extern Toggle PinnedJumpReturn;
extern Toggle HidePinnedForever;
extern Toggle GhostMenuSwitch;
extern Toggle GhostChatOverrides;
extern Toggle ProxyCleanup;
extern Toggle ProxyConnectChoice;
extern Toggle ProxyAggressiveRotation;
extern Toggle SaveStickers;
extern Toggle SendStickerWithoutPack;
extern Toggle WebPreviewReplacements;
extern Toggle WebPreviewReplaceOnPaste;
extern Toggle StickerPackZip;
extern Toggle RefreshStickerSet;
extern Toggle AvatarOpensProfile;
extern Toggle CrashReport;
extern Toggle CrashRestart;
extern Toggle RememberLastSeen;
extern Toggle LocalMessageEdit;
extern Toggle ShadowBan;
extern Toggle HiddenForumTopics;
extern Toggle CustomAppFont;
extern Toggle CustomMonospaceFont;
extern Toggle DisableDeletedReplies;
extern Toggle DisableCallDebugUpload;
extern Toggle WarnLinkMismatch;
extern Toggle ConfirmBotCommands;
extern Toggle SendServerError;
extern Toggle MemberMessages;
extern Toggle ProfileRestrictions;
extern Toggle AskVoiceChatIdentity;
extern Toggle ProxyListMenu;
extern Toggle ProxySortByPing;
extern Toggle FolderGroups;
extern Toggle LocalFolders;
extern Toggle CurrencyLens;
extern Toggle WideChannelMedia;
[[nodiscard]] QString CurrencyLensTarget();
void SetCurrencyLensTarget(const QString &code);
extern Toggle MassDelete;
extern Toggle ConversionProgress;
extern Toggle LlmTranslate;
extern Toggle AiCompose;
extern Toggle FreeTranscription;
extern Toggle AiSummary;
extern Toggle AllowInsecureAi;
[[nodiscard]] QString TranslationProvider();
void SetTranslationProvider(const QString &provider);
[[nodiscard]] QString LibreTranslateUrl();
void SetLibreTranslateUrl(const QString &url);
[[nodiscard]] QString LibreTranslateKey();
void SetLibreTranslateKey(const QString &key);
[[nodiscard]] QString GoogleCloudTranslateKey();
void SetGoogleCloudTranslateKey(const QString &key);
[[nodiscard]] QString DeepLTranslateKey();
void SetDeepLTranslateKey(const QString &key);
[[nodiscard]] QString MicrosoftTranslateKey();
void SetMicrosoftTranslateKey(const QString &key);
[[nodiscard]] QString MicrosoftTranslateRegion();
void SetMicrosoftTranslateRegion(const QString &region);
[[nodiscard]] int TranslationStyle();
void SetTranslationStyle(int style);
[[nodiscard]] QString TranslationLlmPrompt();
void SetTranslationLlmPrompt(const QString &prompt);
extern Toggle GoogleTranslateFallback;
extern Toggle HideDialogsMenu;
extern Toggle MediaShare;

[[nodiscard]] QString CustomAppFontPath();
void SetCustomAppFontPath(const QString &path);
[[nodiscard]] QString CustomMonospaceFontPath();
void SetCustomMonospaceFontPath(const QString &path);

} // namespace Config
} // namespace Entiny
