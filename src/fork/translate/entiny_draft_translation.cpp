#include "entiny/translate/entiny_draft_translation.h"

#include "core/application.h"
#include "core/core_settings.h"
#include "data/data_peer.h"
#include "entiny/config/entiny_config.h"
#include "entiny/vault/entiny_vault.h"
#include "entiny/vault/entiny_vault_file.h"
#include "lang/lang_keys.h"
#include "lang/translate_provider.h"
#include "styles/style_layers.h"
#include "ui/boxes/choose_language_box.h"
#include "ui/layers/generic_box.h"
#include "ui/widgets/labels.h"
#include "ui/widgets/fields/input_field.h"
#include "ui/widgets/popup_menu.h"
#include "styles/style_menu_icons.h"

#include <algorithm>
#include <QtGui/QTextCursor>
#include "window/window_session_controller.h"

#ifndef TDESKTOP_DISABLE_SPELLCHECK
#include "spellcheck/platform/platform_language.h"
#endif

namespace Entiny::DraftTranslation {
namespace {

const auto kLanguage = u"outgoing_translation_language"_q;

struct State {
	explicit State(not_null<Main::Session*> session)
	: code(QString::fromUtf8(Vault::Read(session->local(), kLanguage))) {
	}

	void save() {
	}

	QString code;
	bool pending = false;
};

LanguageId OutgoingLanguage(not_null<Main::Session*> session) {
	const auto &code = Vault::ForSession<State>(session).code;
	return code.isEmpty()
		? Core::App().settings().translateTo()
		: LanguageId::FromName(code);
}

void PreviewBox(
		not_null<Ui::GenericBox*> box,
		TextWithTags result,
		Fn<void(TextWithTags)> use) {
	box->setTitle(tr::lng_context_translate());
	box->setWidth(st::boxWideWidth);
	const auto label = box->addRow(object_ptr<Ui::FlatLabel>(
		box,
		rpl::single(TextWithEntities{
			result.text,
			TextUtilities::ConvertTextTagsToEntities(result.tags),
		}),
		st::boxLabel));
	label->setBreakEverywhere(true);
	label->setSelectable(true);
	box->addButton(tr::lng_box_ok(), [=] {
		if (Config::InputTranslate.current()) {
			use(result);
		}
		box->closeBox();
	});
	box->addButton(tr::lng_cancel(), [=] { box->closeBox(); });
}

void ProgressBox(
		not_null<Ui::GenericBox*> box,
		not_null<Window::SessionController*> controller,
		not_null<PeerData*> peer,
		TextWithTags text,
		LanguageId to,
		Fn<void(TextWithTags)> send,
		bool preview) {
	box->setTitle(preview ? tr::lng_context_translate() : tr::lng_entiny_translate_on_send());
	box->addRow(object_ptr<Ui::FlatLabel>(
		box, tr::lng_contacts_loading(), st::boxLabel));
	box->addButton(tr::lng_cancel(), [=] { box->closeBox(); });
	const auto session = &controller->session();
	auto &state = Vault::ForSession<State>(session);
	state.pending = true;
	box->boxClosing() | rpl::on_next([weak = base::make_weak(session)] {
		if (const auto session = weak.get()) {
			Vault::ForSession<State>(session).pending = false;
		}
	}, box->lifetime());
	const auto entities = TextUtilities::ConvertTextTagsToEntities(text.tags);
	const auto hasQuote = std::ranges::any_of(entities, [](const EntityInText &entity) {
		return entity.type() == EntityType::Blockquote;
	});
	const auto holder = box->lifetime().make_state<
		std::unique_ptr<Ui::TranslateProvider>>(Ui::CreateTranslateProvider(session, peer->allowsForwarding() && !hasQuote));
	auto request = Ui::PrepareTranslateProviderRequest(
		holder->get(),
		peer,
		MsgId(),
		{
			text.text,
			entities,
		});
	const auto weak = base::make_weak(box.get());
	const auto weakController = base::make_weak(controller);
	(*holder)->request(std::move(request), to, [=](
			Ui::TranslateProviderResult result) {
		if (const auto strong = weak.get()) {
			crl::on_main(strong, [=, result = std::move(result)] {
				strong->closeBox();
				const auto controller = weakController.get();
				if (!controller) {
					return;
				}
				if (preview ? !Config::InputTranslate.current()
						: !Config::TranslateOnSend.current()) {
					return;
				}
				if (!result.text || result.text->text.trimmed().isEmpty()) {
					controller->showToast(tr::lng_entiny_translate_on_send_error(
						tr::now,
						lt_error,
						tr::lng_translate_box_error(tr::now)));
					return;
				}
				auto translated = TextWithTags{
					result.text->text,
					TextUtilities::ConvertEntitiesToTextTags(result.text->entities),
				};
				if (preview) {
					controller->show(Box(PreviewBox, std::move(translated), send));
				} else {
					send(std::move(translated));
				}
			});
		}
	});
}

}

void ChooseLanguage(not_null<Window::SessionController*> controller) {
	const auto session = &controller->session();
	auto selected = std::vector<LanguageId>();
	if (const auto id = OutgoingLanguage(session)) {
		selected.push_back(id);
	}
	controller->show(Box(
		Ui::ChooseLanguageBox,
		tr::lng_entiny_outgoing_translation_language(),
		Fn<void(std::vector<LanguageId>)>([=](std::vector<LanguageId> ids) {
			if (ids.empty()) {
				return;
			}
			auto &state = Vault::ForSession<State>(session);
			state.code = ids.front().twoLetterCode();
			Vault::Write(session->local(), kLanguage, state.code.toUtf8());
		}),
		std::move(selected),
		false,
		nullptr));
}

void AddInputAction(
		not_null<Window::SessionController*> controller,
		not_null<Ui::InputField*> field,
		Fn<PeerData*()> peer) {
	field->addContextMenuHook([=](Ui::InputField::ContextMenuRequest request) {
		if (!Config::InputTranslate.current() || field->empty() || !peer()) {
			return;
		}
		request.customizePopupMenu([=](not_null<Ui::PopupMenu*> popup) {
			const auto cursor = field->textCursor();
			const auto select = cursor.hasSelection();
			popup->addAction((select
				? tr::lng_context_translate_selected
				: tr::lng_context_translate)(tr::now), crl::guard(field, [=] {
				const auto current = peer();
				const auto session = &controller->session();
				if (!current || Vault::ForSession<State>(session).pending) {
					return;
				}
				const auto before = select ? field->getTextWithTagsPart(
					0, cursor.selectionStart()) : TextWithTags();
				const auto after = select ? field->getTextWithTagsPart(
					cursor.selectionEnd()) : TextWithTags();
				const auto original = field->getTextWithTags();
				const auto part = select ? field->getTextWithTagsPart(
					cursor.selectionStart(), cursor.selectionEnd()) : original;
				if (part.text.trimmed().isEmpty()) {
					return;
				}
				auto to = OutgoingLanguage(session);
				if (!to) {
					to = LanguageId::FromName(u"en"_q);
				}
				const auto apply = crl::guard(field, [=](TextWithTags result) {
					if (peer() != current || field->getTextWithTags() != original) {
						return;
					}
					auto replaced = before;
					const auto append = [&](const TextWithTags &part) {
						const auto offset = int(replaced.text.size());
						replaced.text += part.text;
						for (auto tag : part.tags) {
							tag.offset += offset;
							replaced.tags.push_back(std::move(tag));
						}
					};
					append(result);
					append(after);
					field->setTextWithTags(replaced);
				});
				controller->show(Box(
					ProgressBox,
					controller,
					current,
					part,
					to,
					Fn<void(TextWithTags)>(apply),
					true));
			}), &st::menuIconTranslate);
		});
	});
}

bool InterceptSend(
		not_null<Window::SessionController*> controller,
		not_null<PeerData*> peer,
		const TextWithTags &text,
		Fn<void(TextWithTags)> send) {
	if (!Config::TranslateOnSend.current()) {
		return false;
	}
	const auto content = QStringView(text.text).trimmed();
	if (content.isEmpty() || content.startsWith(u'/')) {
		return false;
	}
	const auto session = &controller->session();
	const auto to = OutgoingLanguage(session);
	if (!to) {
		return false;
	}
#ifndef TDESKTOP_DISABLE_SPELLCHECK
	const auto detected = Platform::Language::Recognize(content);
	if (detected.known() && detected == to) {
		return false;
	}
#endif
	if (Vault::ForSession<State>(session).pending) {
		controller->showToast(tr::lng_entiny_translation_in_progress(tr::now));
		return true;
	}
	controller->show(Box(
		ProgressBox, controller, peer, text, to, std::move(send), false));
	return true;
}

}
