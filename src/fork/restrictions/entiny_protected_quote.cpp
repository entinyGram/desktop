#include "entiny/restrictions/entiny_protected_quote.h"

#include "api/api_common.h"
#include "apiwrap.h"
#include "data/data_changes.h"
#include "data/data_media_types.h"
#include "data/data_chat_participant_status.h"
#include "data/data_groups.h"
#include "data/data_peer.h"
#include "data/data_session.h"
#include "data/data_thread.h"
#include "data/data_types.h"
#include "entiny/config/entiny_config.h"
#include "history/history.h"
#include "history/history_item.h"
#include "history/view/history_view_element.h"
#include "data/data_drafts.h"
#include "lang/lang_keys.h"
#include "main/main_session.h"
#include "ui/text/text_entity.h"
#include "ui/toast/toast.h"
#include "ui/widgets/popup_menu.h"
#include "window/window_peer_menu.h"
#include "window/window_session_controller.h"
#include "styles/style_menu_icons.h"

namespace Entiny::ProtectedQuote {
namespace {

[[nodiscard]] TextWithEntities SourceText(
		not_null<HistoryItem*> item,
		const HistoryView::SelectedQuote &quote) {
	if (!quote.highlight.quote.empty()) {
		return quote.highlight.quote;
	} else if (!item->originalText().empty()) {
		return item->originalText();
	}
	if (const auto group = item->history()->owner().groups().find(item)) {
		for (const auto &entry : group->items) {
			if (!entry->originalText().empty()) {
				return entry->originalText();
			}
		}
	}
	return TextWithEntities();
}

[[nodiscard]] TextWithTags BuildQuote(
		const QString &title,
		const TextWithEntities &body) {
	auto text = title;
	text.append(QChar('\n')).append(body.text);
	const auto shift = int(text.size() - body.text.size());
	auto entities = EntitiesInText();
	entities.push_back(
		EntityInText(EntityType::Blockquote, 0, int(text.size())));
	entities.push_back(
		EntityInText(EntityType::Bold, 0, int(title.size())));
	for (const auto &entity : body.entities) {
		const auto type = entity.type();
		if (type != EntityType::Blockquote && type != EntityType::Pre) {
			auto shifted = entity;
			shifted.shiftRight(shift);
			entities.push_back(shifted);
		}
	}
	auto result = TextWithTags();
	result.text = text.append(QChar('\n'));
	result.tags = TextUtilities::ConvertEntitiesToTextTags(entities);
	return result;
}

bool PutIntoDraft(
		not_null<Window::SessionController*> controller,
		not_null<Data::Thread*> thread,
		TextWithTags text) {
	const auto history = thread->owningHistory();
	const auto topicRootId = thread->topicRootId();
	const auto monoforumPeerId = thread->monoforumPeerId();
	const auto draft = history->localDraft(topicRootId, monoforumPeerId);
	if (!Data::CanSendTexts(thread)
		|| (draft && draft->hasRichMessage())) {
		controller->showToast(tr::lng_share_cant(tr::now));
		return false;
	}
	auto reply = FullReplyTo();
	auto suggest = SuggestOptions();
	auto webpage = Data::WebPageDraft();
	if (draft) {
		const auto shift = int(text.text.size());
		text.text += draft->textWithTags.text;
		for (auto tag : draft->textWithTags.tags) {
			tag.offset += shift;
			text.tags.push_back(tag);
		}
		reply = draft->reply;
		suggest = draft->suggest;
		webpage = draft->webpage;
	}
	reply.topicRootId = topicRootId;
	reply.monoforumPeerId = monoforumPeerId;
	const auto end = int(text.text.size());
	history->setLocalDraft(std::make_unique<Data::Draft>(
		text,
		reply,
		suggest,
		MessageCursor(end, end, Ui::kQFixedMax),
		webpage));
	history->clearLocalEditDraft(topicRootId, monoforumPeerId);
	history->session().changes().entryUpdated(
		thread,
		Data::EntryUpdate::Flag::LocalDraftSet);
	controller->showThread(thread);
	return true;
}

} // namespace

void AddForwardAction(
		not_null<Ui::PopupMenu*> menu,
		not_null<Window::SessionController*> controller,
		HistoryItem *item) {
	if (!Config::AllowProtectedForward.current()
		|| !item
		|| !item->isRegular()
		|| item->isService()
		|| item->isEphemeral()
		|| item->isSponsored()
		|| item->richPage()
		|| (item->media() && !item->media()->webpage())
		|| (&item->history()->session() != &controller->session())
		|| (!item->forbidsForward()
			&& item->history()->peer->allowsForwarding())) {
		return;
	}
	auto body = item->originalText();
	TextUtilities::Trim(body);
	if (body.empty()) {
		return;
	}
	auto text = TextWithTags{
		body.text,
		TextUtilities::ConvertEntitiesToTextTags(body.entities),
	};
	menu->addAction(tr::lng_context_forward_msg(tr::now), [=] {
		if (controller->showFrozenError()) {
			return;
		}
		Window::ShowChooseRecipientBox(controller, [=](
				not_null<Data::Thread*> thread) {
			if (!Data::CanSendTexts(thread)
				|| thread->peer()->starsPerMessageChecked()
				|| thread->peer()->slowmodeSecondsLeft()) {
				controller->showToast(tr::lng_share_cant(tr::now));
				return false;
			}
			auto action = Api::SendAction(thread);
			action.clearDraft = false;
			auto message = Api::MessageToSend(action);
			message.textWithTags = text;
			message.webPage.removed = true;
			thread->session().api().sendMessage(std::move(message));
			return true;
		}, tr::lng_context_forward_msg());
	}, &st::menuIconForward);
}

void AddAction(
		not_null<Ui::PopupMenu*> menu,
		not_null<Window::SessionController*> controller,
		HistoryItem *item,
		const HistoryView::SelectedQuote &quote) {
	const auto source = quote.item ? quote.item : item;
	if (!Config::QuoteProtected.current()
		|| !source
		|| !source->isRegular()
		|| source->isService()
		|| (&source->history()->session() != &controller->session())
		|| (!source->forbidsForward()
			&& source->history()->peer->allowsForwarding())) {
		return;
	}
	auto body = SourceText(source, quote);
	TextUtilities::Trim(body);
	if (body.empty()) {
		return;
	}
	const auto text = BuildQuote(source->history()->peer->name(), body);
	menu->addAction(tr::lng_entiny_quote_to_chat(tr::now), [=] {
		Window::ShowChooseRecipientBox(
			controller,
			[=](not_null<Data::Thread*> thread) {
				return PutIntoDraft(controller, thread, text);
			},
			tr::lng_entiny_quote_to_chat());
	}, &st::menuIconReply);
}

} // namespace Entiny::ProtectedQuote
