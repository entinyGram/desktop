#include "entiny/links/entiny_link_mismatch.h"

#include "core/application.h"
#include "core/click_handler_types.h"
#include "entiny/config/entiny_config.h"
#include "lang/lang_keys.h"
#include "ui/boxes/confirm_box.h"
#include "ui/layers/show.h"
#include "window/window_controller.h"
#include "window/window_session_controller.h"
#include "styles/style_calls.h"

#include <QtCore/QChar>
#include <QtCore/QUrl>

namespace Entiny::Links {
namespace {

[[nodiscard]] bool IsSpoofControl(char32_t ch) {
	return (ch >= 0x200B && ch <= 0x200F)
		|| (ch >= 0x202A && ch <= 0x202E)
		|| (ch >= 0x2066 && ch <= 0x2069)
		|| (ch == 0xFEFF);
}

[[nodiscard]] bool HasSpoofControls(const QString &text) {
	for (const auto ch : text.toUcs4()) {
		if (IsSpoofControl(ch)) {
			return true;
		}
	}
	return false;
}

[[nodiscard]] QString StripSpoofControls(const QString &text) {
	auto result = QString();
	result.reserve(text.size());
	for (const auto ch : text.toUcs4()) {
		if (!IsSpoofControl(ch)) {
			if (QChar::requiresSurrogates(ch)) {
				result.append(QChar::highSurrogate(ch));
				result.append(QChar::lowSurrogate(ch));
			} else {
				result.append(QChar(ushort(ch)));
			}
		}
	}
	return result;
}

[[nodiscard]] QString SanitizeTarget(const QString &target) {
	auto result = QString();
	result.reserve(target.size());
	for (const auto ch : target.toUcs4()) {
		const auto category = QChar::category(ch);
		if (category == QChar::Other_Control
			|| category == QChar::Other_Format) {
			result.append(QChar(0xFFFD));
		} else if (QChar::requiresSurrogates(ch)) {
			result.append(QChar::highSurrogate(ch));
			result.append(QChar::lowSurrogate(ch));
		} else {
			result.append(QChar(ushort(ch)));
		}
	}
	return result;
}

[[nodiscard]] bool IsValidStd3Host(const QByteArray &ace) {
	if (ace.isEmpty()) {
		return false;
	}
	auto labelStart = true;
	auto lastWasDash = false;
	for (const auto ch : ace) {
		if (ch == '.') {
			if (labelStart || lastWasDash) {
				return false;
			}
			labelStart = true;
			lastWasDash = false;
			continue;
		}
		const auto alnum = (ch >= 'a' && ch <= 'z')
			|| (ch >= 'A' && ch <= 'Z')
			|| (ch >= '0' && ch <= '9');
		if (!alnum && ch != '-') {
			return false;
		}
		if (labelStart && ch == '-') {
			return false;
		}
		labelStart = false;
		lastWasDash = (ch == '-');
	}
	return !labelStart && !lastWasDash;
}

[[nodiscard]] QString ExtractHost(const QString &raw) {
	const auto value = StripSpoofControls(raw.trimmed());
	if (value.isEmpty()) {
		return QString();
	}
	const auto candidate = value.startsWith(u"//"_q)
		? (u"https:"_q + value)
		: value.contains(u"://"_q)
		? value
		: (u"https://"_q + value);
	const auto url = QUrl(candidate, QUrl::StrictMode);
	if (!url.isValid()) {
		return QString();
	}
	const auto scheme = url.scheme().toLower();
	if (scheme != u"http"_q && scheme != u"https"_q) {
		return QString();
	}
	const auto authority = url.authority(QUrl::FullyEncoded);
	if (authority.isEmpty()) {
		return QString();
	}
	const auto at = authority.lastIndexOf(u'@');
	const auto hostPort = (at >= 0) ? authority.mid(at + 1) : authority;
	if (hostPort.startsWith(u'[')) {
		return url.host().toLower();
	}
	const auto colon = hostPort.indexOf(u':');
	auto name = (colon >= 0) ? hostPort.left(colon) : hostPort;
	while (name.endsWith(u'.')) {
		name.chop(1);
	}
	if (name.isEmpty()) {
		return QString();
	}
	const auto ace = QUrl::toAce(name).toLower();
	if (!IsValidStd3Host(ace)) {
		return QString();
	}
	return QString::fromLatin1(ace);
}

[[nodiscard]] QString WithoutWww(const QString &host) {
	return host.startsWith(u"www."_q) ? host.mid(4) : host;
}

[[nodiscard]] QString TelegramPath(const QString &value) {
	const auto schemeEnd = value.indexOf(u"://"_q);
	auto rest = (schemeEnd >= 0) ? value.mid(schemeEnd + 3) : value;
	while (rest.startsWith(u'/')) {
		rest.remove(0, 1);
	}
	const auto slash = rest.indexOf(u'/');
	if (slash < 0) {
		return QString();
	}
	auto path = rest.mid(slash + 1);
	for (const auto sep : { u'?', u'#' }) {
		if (const auto index = path.indexOf(sep); index >= 0) {
			path.truncate(index);
		}
	}
	while (path.endsWith(u'/')) {
		path.chop(1);
	}
	return path;
}

[[nodiscard]] bool HasHttpAuthorityUserInfo(const QString &target) {
	if (!target.startsWith(u"http"_q, Qt::CaseInsensitive)) {
		return false;
	}
	const auto schemeEnd = target.indexOf(u"://"_q);
	if (schemeEnd < 0) {
		return false;
	}
	auto after = target.mid(schemeEnd + 3);
	for (const auto sep : { u'/', u'?', u'#' }) {
		if (const auto index = after.indexOf(sep); index >= 0) {
			after.truncate(index);
		}
	}
	return after.contains(u'@');
}

} // namespace

bool IsSuspicious(const QString &label, const QString &target) {
	if (target.isEmpty()
		|| target.startsWith(u"internal:"_q, Qt::CaseInsensitive)) {
		return false;
	}
	const auto shown = label.trimmed();
	if (shown == target
		&& !HasSpoofControls(target)
		&& !target.contains(u'@')) {
		return false;
	}
	const auto actual = ExtractHost(target);
	if (HasSpoofControls(target)) {
		return true;
	}
	if (HasHttpAuthorityUserInfo(target)) {
		return true;
	}
	if (shown.startsWith(u'@') || shown.startsWith(u'#')) {
		return false;
	}
	const auto expected = ExtractHost(shown);
	if (expected.isEmpty()) {
		return false;
	}
	if (!expected.contains(u'.') && !shown.contains(u"://"_q)) {
		return false;
	}
	if (HasSpoofControls(shown) || actual.isEmpty()) {
		return true;
	}
	const auto expectedHost = WithoutWww(expected);
	const auto actualHost = WithoutWww(actual);
	if (expectedHost != actualHost) {
		return true;
	}
	if (shown.startsWith(u"https://"_q, Qt::CaseInsensitive)
		&& target.startsWith(u"http://"_q, Qt::CaseInsensitive)) {
		return true;
	}
	if (actualHost == u"t.me"_q || actualHost == u"telegram.me"_q) {
		return TelegramPath(shown) != TelegramPath(target);
	}
	return false;
}

bool WarnIfMisleading(
		const QString &shown,
		const QString &target,
		const QVariant &context,
		Fn<void(QVariant)> proceed) {
	if (!Config::WarnLinkMismatch.current()) {
		return false;
	}
	const auto my = context.value<ClickHandlerContext>();
	if (my.entinySkipLinkConfirm || my.keepWebAuthTokens) {
		return false;
	}
	if (!IsSuspicious(shown, target)) {
		return false;
	}
	const auto controller = my.sessionWindow.get();
	const auto use = controller
		? &controller->window()
		: Core::App().activeWindow();
	if (!my.show && !use) {
		return false;
	}
	if (!my.show) {
		Core::App().hideMediaView();
	}
	const auto destination = ExtractHost(target);
	const auto safe = SanitizeTarget(target);
	const auto isolatedSafe = QString(QChar(0x2066))
		+ safe
		+ QString(QChar(0x2069));
	const auto message = destination.isEmpty()
		? isolatedSafe
		: (QString(QChar(0x2066))
			+ destination
			+ QString(QChar(0x2069))
			+ u"\n\n"_q
			+ isolatedSafe);
	auto box = Ui::MakeConfirmBox({
		.text = rpl::single(message),
		.confirmed = [=](Fn<void()> &&hide) {
			hide();
			auto next = my;
			next.entinySkipLinkConfirm = true;
			proceed(QVariant::fromValue(std::move(next)));
		},
		.confirmText = tr::lng_open_link(),
		.labelStyle = my.dark ? &st::groupCallBoxLabel : nullptr,
		.title = tr::lng_entiny_link_mismatch_title(),
	});
	if (my.show) {
		my.show->showBox(std::move(box));
	} else {
		use->show(std::move(box));
		use->activate();
	}
	return true;
}

} // namespace Entiny::Links
