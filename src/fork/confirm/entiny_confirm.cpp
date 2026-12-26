#include "entiny/confirm/entiny_confirm.h"

#include "chat_helpers/compose/compose_show.h"
#include "chat_helpers/tabbed_selector.h"
#include "data/data_document.h"
#include "data/stickers/data_stickers.h"
#include "entiny/config/entiny_config.h"
#include "inline_bots/inline_bot_result.h"
#include "lang/lang_keys.h"
#include "ui/boxes/confirm_box.h"
#include "ui/layers/show.h"

namespace Entiny::Confirm {
namespace {

auto Resending = false;

[[nodiscard]] bool Ask(
		const std::shared_ptr<ChatHelpers::Show> &show,
		DocumentData *document,
		Fn<void()> send) {
	if (Resending || !document) {
		return false;
	}
	const auto sticker = document->sticker();
	if (sticker
		? (sticker->setType == Data::StickersType::Emoji
			|| !Config::ConfirmSendStickers.current())
		: (!document->isAnimation()
			|| document->isVideoMessage()
			|| !Config::ConfirmSendGifs.current())) {
		return false;
	}
	show->show(Ui::MakeConfirmBox({
		.text = (sticker
			? tr::lng_entiny_confirm_sticker_text
			: tr::lng_entiny_confirm_gif_text)(),
		.confirmed = [=](Fn<void()> &&close) {
			const auto confirmed = send;
			close();
			Resending = true;
			confirmed();
			Resending = false;
		},
		.confirmText = tr::lng_send_button(),
	}));
	return true;
}

} // namespace

bool HoldsDocument(
		std::shared_ptr<ChatHelpers::Show> show,
		not_null<DocumentData*> document,
		Fn<void()> send) {
	return Ask(show, document, std::move(send));
}

bool HoldsFile(
		std::shared_ptr<ChatHelpers::Show> show,
		const ChatHelpers::FileChosen &chosen,
		Fn<void(ChatHelpers::FileChosen &&)> send) {
	return !chosen.needsCaption && Ask(show, chosen.document, [=] {
		auto copy = chosen;
		send(std::move(copy));
	});
}

bool HoldsResult(
		std::shared_ptr<ChatHelpers::Show> show,
		const InlineBots::ResultSelected &selected,
		Fn<void(const InlineBots::ResultSelected &)> send) {
	return Ask(show, selected.result->document(), [=] {
		send(selected);
	});
}

bool HoldsBotCommand(
		std::shared_ptr<Ui::Show> show,
		const QString &command,
		Fn<void()> send) {
	if (Resending
		|| !Config::ConfirmBotCommands.current()
		|| !show
		|| !show->valid()
		|| command.isEmpty()) {
		return false;
	}
	show->show(Ui::MakeConfirmBox({
		.text = rpl::single(command),
		.confirmed = [=](Fn<void()> &&close) {
			const auto confirmed = send;
			close();
			Resending = true;
			confirmed();
			Resending = false;
		},
		.confirmText = tr::lng_send_button(),
		.title = tr::lng_entiny_confirm_bot_commands(),
	}));
	return true;
}

} // namespace Entiny::Confirm
