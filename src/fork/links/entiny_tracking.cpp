#include "entiny/links/entiny_tracking.h"

#include "entiny/config/entiny_config.h"

#include <QtCore/QStringList>
#include <QtCore/QUrl>

namespace Entiny::Links {
namespace {

[[nodiscard]] bool HostWithin(const QString &host, const QString &domain) {
	return host.endsWith(domain, Qt::CaseInsensitive)
		&& (host.size() == domain.size()
			|| host[host.size() - domain.size() - 1] == '.');
}

[[nodiscard]] bool HasShareIdParameter(const QString &host) {
	return HostWithin(host, u"youtube.com"_q)
		|| HostWithin(host, u"youtu.be"_q)
		|| HostWithin(host, u"spotify.com"_q);
}

[[nodiscard]] bool IsTrackingName(QStringView name, bool shareId) {
	static const auto kNames = {
		u"fbclid"_q,
		u"gclid"_q,
		u"dclid"_q,
		u"gbraid"_q,
		u"wbraid"_q,
		u"msclkid"_q,
		u"yclid"_q,
		u"twclid"_q,
		u"ttclid"_q,
		u"mc_cid"_q,
		u"mc_eid"_q,
		u"igshid"_q,
		u"igsh"_q,
		u"_ga"_q,
		u"_gl"_q,
	};
	if (name.startsWith(u"utm_"_q)
		|| (shareId && !name.compare(u"si"_q))) {
		return true;
	}
	for (const auto &entry : kNames) {
		if (!name.compare(entry)) {
			return true;
		}
	}
	return false;
}

} // namespace

QString WithoutTracking(const QString &url) {
	if (!Config::StripTracking.current()) {
		return url;
	}
	const auto parsed = QUrl(url);
	const auto scheme = parsed.scheme().toLower();
	const auto question = url.indexOf('?');
	const auto hash = url.indexOf('#');
	const auto till = (hash < 0) ? url.size() : hash;
	if (!parsed.isValid()
		|| (scheme != u"https"_q && scheme != u"http"_q)
		|| question < 0
		|| question > till) {
		return url;
	}
	const auto shareId = HasShareIdParameter(parsed.host());
	const auto query = QStringView(url).mid(question + 1, till - question - 1);
	auto kept = QStringList();
	auto removed = false;
	for (const auto part : query.split('&')) {
		const auto equals = part.indexOf('=');
		const auto name = (equals < 0) ? part : part.left(equals);
		if (IsTrackingName(name, shareId)) {
			removed = true;
		} else {
			kept.push_back(part.toString());
		}
	}
	if (!removed) {
		return url;
	}
	auto result = url.left(question);
	if (!kept.isEmpty()) {
		result.append('?').append(kept.join('&'));
	}
	result.append(url.mid(till));
	return result;
}

} // namespace Entiny::Links
