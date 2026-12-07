#include "entiny/chats/entiny_side_button.h"
#include "mainwidget.h"
#include "base/unixtime.h"

#include "boxes/delete_messages_box.h"
#include "boxes/moderate_messages_box.h"
#include "boxes/share_box.h"
#include "boxes/translate_box.h"
#include "data/data_groups.h"
#include "data/data_peer.h"
#include "data/data_session.h"
#include "data/data_types.h"
#include "entiny/restrictions/entiny_restrictions.h"
#include "entiny/chats/entiny_message_details.h"
#include "entiny/vault/entiny_vault.h"
#include "entiny/vault/entiny_vault_file.h"
#include "history/history.h"
#include "history/history_item.h"
#include "history/view/controls/history_view_forward_panel.h"
#include "lang/lang_keys.h"
#include "styles/style_layers.h"
#include "ui/layers/generic_box.h"
#include "ui/text/text_entity.h"
#include "ui/widgets/checkbox.h"
#include "window/window_peer_menu.h"
#include "window/window_session_controller.h"

namespace Entiny::Chats {
namespace {

enum class SideAction {
	Forward = 0,
	Save = 2,
	NoQuote = 4,
	Copy = 5,
	Translate = 6,
	Details = 7,
	Delete = 8,
	Edit = 9,
};

const auto kKey = u"side_button_action"_q;

struct SideActionState {
	explicit SideActionState(not_null<Main::Session*> session)
	: action(SideAction(Vault::Read(session->local(), kKey).toInt())) {
	}

	void save() {
	}

	SideAction action;
};

}

void ChooseSideButtonAction(
		not_null<Ui::GenericBox*> box,
		not_null<Main::Session*> session) {
	box->setTitle(tr::lng_entiny_side_button_action());
	box->setWidth(st::boxWideWidth);
	const auto current = Vault::ForSession<SideActionState>(session).action;
	const auto group = std::make_shared<Ui::RadiobuttonGroup>(int(current));
	const auto add = [&](SideAction action, QString label) {
		box->addRow(object_ptr<Ui::Radiobutton>(
			box, group, int(action), std::move(label)));
	};
	add(SideAction::Forward, tr::lng_context_forward_msg(tr::now));
	add(SideAction::Save, tr::lng_saved_short(tr::now));
	add(SideAction::NoQuote, tr::lng_entiny_forward_no_quote(tr::now));
	add(SideAction::Copy, tr::lng_context_copy_text(tr::now));
	add(SideAction::Translate, tr::lng_entiny_side_translate(tr::now));
	add(SideAction::Details, tr::lng_entiny_message_details(tr::now));
	add(SideAction::Edit, tr::lng_context_edit_msg(tr::now));
	add(SideAction::Delete, tr::lng_context_delete_msg(tr::now));
	box->addButton(tr::lng_settings_save(), [=] {
		const auto action = group->current();
		Vault::ForSession<SideActionState>(session).action = SideAction(action);
		if (action == int(SideAction::Forward)) {
			Vault::Remove(session->local(), kKey);
		} else {
			Vault::Write(session->local(), kKey, QByteArray::number(action));
		}
		box->closeBox();
	});
	box->addButton(tr::lng_cancel(), [=] { box->closeBox(); });
}

bool RunSideButtonAction(
		not_null<Window::SessionController*> controller,
		not_null<HistoryItem*> item) {
	const auto history = item->history();
	const auto session = &history->session();
	switch (Vault::ForSession<SideActionState>(session).action) {
	case SideAction::Save:
		if (history->peer->isSelf() || !item->allowsForward()) {
			return false;
		}
		FastShareMessageToSelf(controller->uiShow(), item);
		return true;
	case SideAction::Delete: {
		if (!item->canDelete() || item->isLocal()) {
			return false;
		}
		auto &owner = history->owner();
		if (const auto group = owner.groups().find(item)) {
			if (ranges::any_of(group->items, [](auto part) {
				return part->isLocal() || !part->canDelete();
			})) {
				return false;
			}
			controller->show(Box<DeleteMessagesBox>(
				session,
				owner.itemsToIds(group->items)));
		} else {
			const auto items = HistoryItemsList{ item };
			if (CanCreateModerateMessagesBox(items)) {
				controller->show(Box(
					CreateModerateMessagesBox,
					ModerateMessagesBoxEntry{ .items = items },
					nullptr,
					DefaultModerateMessagesBoxOptions()));
			} else {
				controller->show(Box<DeleteMessagesBox>(item));
			}
		}
		return true;
	}
	case SideAction::NoQuote: {
		auto ids = history->owner().itemOrItsGroup(item);
		const auto items = history->owner().idsToItems(ids);
		const auto options = Data::ForwardOptions::NoSenderNames;
		if (HistoryView::Controls::NormalizeForwardOptions(
				session, items, options) != options) {
			return false;
		}
		Window::ShowForwardMessagesBox(
			controller,
			Data::ForwardDraft{ std::move(ids), options });
		return true;
	}
	case SideAction::Copy: {
		auto text = item->clipboardText();
		if (!item->allowsForward() || text.empty()) {
			return false;
		}
		TextUtilities::SetClipboardText(text);
		return true;
	}
	case SideAction::Translate: {
		const auto text = item->originalText();
		if (!item->isRegular() || text.empty() || Ui::SkipTranslate(text)) {
			return false;
		}
		controller->show(Box(
			Ui::TranslateBox,
			history->peer,
			item->fullId().msg,
			text,
			::Entiny::Restrictions::ForbidsCopy(item),
			::Entiny::Restrictions::IsCopyRestricted(item)));
		return true;
	}
	case SideAction::Edit:
		return item->allowsEdit(base::unixtime::now())
			&& controller->content()->entinyEditCurrentMessage(item);
	case SideAction::Details:
		if (!item->isRegular()) {
			return false;
		}
		Entiny::MessageDetails::Show(controller, item);
		return true;
	case SideAction::Forward:
		return false;
	}
	return false;
}

}
