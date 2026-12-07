#include "entiny/chats/entiny_input_actions.h"

#include "entiny/config/entiny_config.h"
#include "dialogs/dialogs_key.h"
#include "history/view/controls/history_view_webpage_processor.h"
#include "lang/lang_keys.h"
#include "ui/layers/generic_box.h"
#include "ui/widgets/fields/input_field.h"
#include "ui/widgets/popup_menu.h"
#include "window/window_session_controller.h"
#include "styles/style_layers.h"
#include "styles/style_widgets.h"

#include <algorithm>

namespace Entiny::Chats {
namespace {

TextWithTags ReplaceText(
		const TextWithTags &source,
		const QString &find,
		const QString &replacement) {
	Expects(!find.isEmpty());
	auto result = TextWithTags();
	const auto append = [&](int from, int till) {
		const auto offset = int(result.text.size()) - from;
		result.text += QStringView(source.text).mid(from, till - from);
		for (const auto &tag : source.tags) {
			const auto start = std::max(tag.offset, from);
			const auto end = std::min(tag.offset + tag.length, till);
			if (start < end) {
				result.tags.push_back({ offset + start, end - start, tag.id });
			}
		}
	};
	auto from = 0;
	auto match = source.text.indexOf(find);
	while (match >= 0) {
		append(from, int(match));
		result.text += replacement;
		from = int(match + find.size());
		match = source.text.indexOf(find, from);
	}
	append(from, int(source.text.size()));
	return result;
}

void ReplaceBox(
		not_null<Ui::GenericBox*> box,
		Fn<bool(const QString&, const QString&)> apply) {
	box->setTitle(tr::lng_entiny_find_replace());
	const auto find = box->addRow(object_ptr<Ui::InputField>(
		box, st::defaultInputField, tr::lng_entiny_find_text()));
	const auto replacement = box->addRow(object_ptr<Ui::InputField>(
		box, st::defaultInputField, tr::lng_entiny_replace_with()));
	box->addButton(tr::lng_entiny_replace_all(), [=] {
		const auto text = find->getTextWithTags().text;
		if (text.isEmpty()) {
			find->showError();
		} else if (!apply(text, replacement->getTextWithTags().text)) {
			find->showError();
		} else {
			box->closeBox();
		}
	});
	box->addButton(tr::lng_cancel(), [=] { box->closeBox(); });
}

} // namespace

void AddInputActions(
		not_null<Window::SessionController*> controller,
		not_null<Ui::InputField*> field,
		Fn<HistoryView::Controls::WebpageProcessor*()> preview,
		Fn<void()> saveDraft) {
	field->addContextMenuHook([=](Ui::InputField::ContextMenuRequest request) {
		if (!Config::InputActions.current()) {
			return;
		}
		request.customizePopupMenu([=](not_null<Ui::PopupMenu*> menu) {
			const auto current = preview();
			if (!field->empty()) {
				menu->addAction(tr::lng_entiny_find_replace(tr::now), [=] {
					const auto snapshot = field->getTextWithTags();
					const auto chat = controller->activeChatCurrent();
					const auto weak = base::make_weak(field.get());
					controller->show(Box(ReplaceBox, Fn<bool(const QString&, const QString&)>(
						[=](const QString &find, const QString &replacement) {
							const auto strong = weak.get();
							if (!strong || controller->activeChatCurrent() != chat
								|| strong->getTextWithTags() != snapshot) {
								return true;
							}
							if (!snapshot.text.contains(find)) {
								return false;
							}
							strong->setTextWithTags(ReplaceText(snapshot, find, replacement));
							return true;
						})));
				});
			}
			if (current && !current->disabled()
				&& (!current->links().empty() || current->draft().removed || current->draft().manual)) {
				const auto enable = current->draft().removed;
				menu->addAction((enable
					? tr::lng_entiny_enable_link_preview
					: tr::lng_entiny_disable_link_preview)(tr::now), [=] {
					if (preview() != current) {
						return;
					}
					current->entinySetPreviewVisible(enable);
					saveDraft();
				});
			}
		});
	});
}

} // namespace Entiny::Chats
