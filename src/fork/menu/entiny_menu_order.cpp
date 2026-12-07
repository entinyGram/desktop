#include "entiny/menu/entiny_menu_order.h"

#include "base/algorithm.h"
#include "entiny/config/entiny_config.h"
#include "entiny/vault/entiny_vault.h"
#include "main/main_session.h"
#include "lang/lang_keys.h"
#include "ui/abstract_button.h"
#include "ui/layers/generic_box.h"
#include "ui/painter.h"
#include "ui/widgets/buttons.h"
#include "ui/widgets/labels.h"
#include "ui/wrap/vertical_layout.h"
#include "ui/wrap/vertical_layout_reorder.h"
#include "styles/style_layers.h"
#include "styles/style_menu_icons.h"
#include "styles/style_settings.h"

#include <rpl/rpl.h>

#include <QtCore/QJsonArray>
#include <QtCore/QJsonDocument>
#include <QtCore/QJsonObject>

namespace Entiny::MenuOrder {
namespace {

struct Item {
	QString key;
	tr::phrase<> title;
	bool hideable = true;
};

struct Entry {
	QString key;
	bool enabled = true;
};

[[nodiscard]] const std::vector<Item> &Items(Menu menu) {
	static const auto main = std::vector<Item>{
		{ u"profile"_q, tr::lng_menu_my_profile },
		{ u"new_group"_q, tr::lng_create_group_title },
		{ u"new_channel"_q, tr::lng_create_channel_title },
		{ u"contacts"_q, tr::lng_menu_contacts },
		{ u"calls"_q, tr::lng_menu_calls },
		{ u"saved"_q, tr::lng_saved_messages },
		{ u"wallet"_q, tr::lng_wallet_menu },
		{ u"settings"_q, tr::lng_menu_settings, false },
		{ u"ghost"_q, tr::lng_entiny_ghost, false },
		{ u"restart"_q, tr::lng_restart_button },
		{ u"clear_cache"_q, tr::lng_entiny_menu_clear_cache },
		{ u"night"_q, tr::lng_menu_night_mode },
	};
	static const auto settings = std::vector<Item>{
		{ u"account"_q, tr::lng_settings_my_account },
		{ u"notifications"_q, tr::lng_settings_section_notify },
		{ u"privacy"_q, tr::lng_settings_section_privacy },
		{ u"chat"_q, tr::lng_settings_section_chat_settings },
		{ u"folders"_q, tr::lng_settings_section_filters },
		{ u"advanced"_q, tr::lng_settings_advanced },
		{ u"devices"_q, tr::lng_settings_section_devices },
		{ u"power"_q, tr::lng_settings_power_menu },
		{ u"language"_q, tr::lng_settings_language },
		{ u"premium"_q, tr::lng_premium_summary_title },
		{ u"stars"_q, tr::lng_settings_credits },
		{ u"ton"_q, tr::lng_settings_currency },
		{ u"business"_q, tr::lng_business_title },
		{ u"gift"_q, tr::lng_settings_gift_premium },
		{ u"faq"_q, tr::lng_settings_faq },
		{ u"features"_q, tr::lng_settings_features },
		{ u"ask"_q, tr::lng_settings_ask_question },
	};
	static const auto profile = std::vector<Item>{
		{ u"personal_channel"_q, tr::lng_info_personal_channel_label },
		{ u"phone"_q, tr::lng_info_mobile_label },
		{ u"bio"_q, tr::lng_info_bio_label },
		{ u"username"_q, tr::lng_info_username_label },
		{ u"id"_q, tr::lng_entiny_profile_numeric_id },
		{ u"registration"_q, tr::lng_entiny_profile_estimated_registration },
		{ u"birthday"_q, tr::lng_info_birthday_label },
	};
	static const auto chat = std::vector<Item>{
		{ u"forward_all"_q, tr::lng_entiny_forward_all, false },
		{ u"silent_bell"_q, tr::lng_entiny_bell_in_chat_menu, false },
		{ u"ghost_overrides"_q, tr::lng_entiny_ghost_chat_overrides, false },
		{ u"hide_pinned"_q, tr::lng_entiny_hide_pinned_bar, false },
		{ u"add_folder"_q, tr::lng_filters_menu_add, false },
		{ u"deleted_archive"_q, tr::lng_entiny_deleted_archive, false },
		{ u"local_name"_q, tr::lng_entiny_local_name, false },
	};
	switch (menu) {
	case Menu::Main: return main;
	case Menu::Settings: return settings;
	case Menu::Profile: return profile;
	case Menu::ChatActions: return chat;
	}
	Unexpected("Menu order kind.");
}

[[nodiscard]] QString StorageKey(Menu menu) {
	return (menu == Menu::ChatActions)
		? u"chat_menu_actions_order"_q
		: (menu == Menu::Main)
		? u"main_menu_order"_q
		: u"settings_rows_order"_q;
}

[[nodiscard]] QJsonArray ReadOrder(Menu menu, ::Main::Session *session) {
	if (menu != Menu::Profile) {
		return StoredList(StorageKey(menu));
	}
	return (session && Config::ProfileInfoOrder.current())
		? QJsonDocument::fromJson(Vault::Read(
			session->local(),
			u"profile_info_rows"_q)).array()
		: QJsonArray();
}

void WriteOrder(Menu menu, const QJsonArray &rows, ::Main::Session *session) {
	if (menu != Menu::Profile) {
		StoreList(StorageKey(menu), rows);
	} else if (session) {
		const auto key = u"profile_info_rows"_q;
		if (rows.isEmpty()) {
			Vault::Remove(session->local(), key);
		} else {
			Vault::Write(session->local(), key, QJsonDocument(rows).toJson(
				QJsonDocument::Compact));
		}
	}
}

[[nodiscard]] const Item *Find(Menu menu, const QString &key) {
	for (const auto &item : Items(menu)) {
		if (item.key == key) {
			return &item;
		}
	}
	return nullptr;
}

[[nodiscard]] bool Contains(
		const std::vector<Entry> &entries,
		const QString &key) {
	return ranges::contains(entries, key, &Entry::key);
}

[[nodiscard]] std::vector<Entry> Current(Menu menu, ::Main::Session *session = nullptr) {
	auto result = std::vector<Entry>();
	for (const auto &value : ReadOrder(menu, session)) {
		const auto object = value.toObject();
		const auto key = object.value(u"k"_q).toString();
		const auto item = Find(menu, key);
		if (item && !Contains(result, key)) {
			result.push_back({
				key,
				!item->hideable || object.value(u"e"_q).toBool(true),
			});
		}
	}
	for (const auto &item : Items(menu)) {
		if (!Contains(result, item.key)) {
			result.push_back({ item.key, true });
		}
	}
	return result;
}

void Save(Menu menu, const std::vector<Entry> &entries, ::Main::Session *session) {
	auto list = QJsonArray();
	for (const auto &entry : entries) {
		list.push_back(QJsonObject{
			{ u"k"_q, entry.key },
			{ u"e"_q, entry.enabled },
		});
	}
	WriteOrder(menu, list, session);
}

[[nodiscard]] QString KeyOf(not_null<QWidget*> row) {
	const auto own = row->property(kProperty).toString();
	if (!own.isEmpty()) {
		return own;
	}
	for (const auto child : row->findChildren<QWidget*>()) {
		const auto key = child->property(kProperty).toString();
		if (!key.isEmpty()) {
			return key;
		}
	}
	return QString();
}

} // namespace

QStringList ChatActionKeys() {
	auto result = QStringList();
	for (const auto &entry : Current(Menu::ChatActions)) {
		result.push_back(entry.key);
	}
	return result;
}

bool Shown(Menu menu, const QString &key) {
	for (const auto &entry : Current(menu)) {
		if (entry.key == key) {
			return entry.enabled;
		}
	}
	return true;
}

rpl::producer<bool> RowShown(
		Menu menu,
		const QString &key,
		rpl::producer<bool> shown) {
	if (!Shown(menu, key)) {
		return rpl::single(false);
	}
	return shown;
}

static void ApplyOrder(
		not_null<::Ui::VerticalLayout*> container,
		Menu menu,
		::Main::Session *session) {
	if (ReadOrder(menu, session).isEmpty()) {
		return;
	}
	auto slots = std::vector<int>();
	auto present = base::flat_map<QString, QWidget*>();
	for (auto i = 0; i != container->count(); ++i) {
		const auto row = container->widgetAt(i);
		const auto key = KeyOf(row.get());
		if (!key.isEmpty() && !present.contains(key)) {
			slots.push_back(i);
			present.emplace(key, row.get());
		}
	}
	auto next = 0;
	for (const auto &entry : Current(menu, session)) {
		const auto i = present.find(entry.key);
		if (i == end(present)) {
			continue;
		}
		const auto to = slots[next++];
		auto from = to;
		while (container->widgetAt(from).get() != i->second) {
			++from;
		}
		if (from != to) {
			container->reorderRows(from, to);
			container->reorderRows(to + 1, from);
		}
	}
}

static void OrderBoxFor(
		not_null<::Ui::GenericBox*> box,
		Menu menu,
		::Main::Session *session) {
	box->setTitle((menu == Menu::Profile)
		? tr::lng_entiny_profile_info_rows_order()
		: (menu == Menu::Main)
		? tr::lng_entiny_order_main_menu()
		: (menu == Menu::ChatActions)
		? tr::lng_entiny_chat_menu_order()
		: tr::lng_entiny_order_settings_rows());
	box->addRow(object_ptr<::Ui::FlatLabel>(
		box,
		(menu == Menu::Profile)
			? tr::lng_entiny_profile_info_rows_order_info()
			: tr::lng_entiny_order_about(),
		st::boxLabel));
	const auto layout = box->addRow(
		object_ptr<::Ui::VerticalLayout>(box),
		style::margins());
	const auto entries = box->lifetime().make_state<std::vector<Entry>>(
		Current(menu, session));
	auto handles = std::vector<::Ui::AbstractButton*>();
	for (const auto &entry : *entries) {
		const auto item = Find(menu, entry.key);
		const auto button = layout->add(object_ptr<::Ui::SettingsButton>(
			layout,
			item->title(),
			st::settingsButton));
		const auto handle = ::Ui::CreateChild<::Ui::AbstractButton>(button);
		handle->setCursor(Qt::SizeVerCursor);
		handle->paintRequest(
		) | rpl::on_next([=] {
			auto p = QPainter(handle);
			st::menuIconReorder.paintInCenter(p, handle->rect());
		}, handle->lifetime());
		button->heightValue(
		) | rpl::on_next([=](int height) {
			handle->setGeometry(0, 0, st::settingsButton.padding.left(), height);
		}, handle->lifetime());
		handles.push_back(handle);

		if (item->hideable) {
			button->toggleOn(rpl::single(entry.enabled));
			button->toggledChanges(
			) | rpl::on_next([=, key = entry.key](bool enabled) {
				for (auto &value : *entries) {
					if (value.key == key) {
						value.enabled = enabled;
					}
				}
				Save(menu, *entries, session);
			}, button->lifetime());
		}
	}
	const auto reorder = box->lifetime().make_state<
		::Ui::VerticalLayoutReorder>(layout);
	reorder->setMouseEventProxy([=](int index) {
		return not_null<::Ui::RpWidget*>(handles[index]);
	});
	reorder->updates(
	) | rpl::on_next([=](::Ui::VerticalLayoutReorder::Single data) {
		using State = ::Ui::VerticalLayoutReorder::State;
		if (data.state == State::Applied
			&& data.oldPosition != data.newPosition) {
			base::reorder(*entries, data.oldPosition, data.newPosition);
			Save(menu, *entries, session);
		}
	}, box->lifetime());
	reorder->start();

	box->addButton(tr::lng_close(), [=] {
		box->closeBox();
	});
	box->addLeftButton(tr::lng_entiny_order_reset(), [=] {
		WriteOrder(menu, QJsonArray(), session);
		box->closeBox();
	});
}

void OrderBox(not_null<::Ui::GenericBox*> box, Menu menu) {
	OrderBoxFor(box, menu, nullptr);
}

void ProfileOrderBox(
		not_null<::Ui::GenericBox*> box,
		not_null<::Main::Session*> session) {
	OrderBoxFor(box, Menu::Profile, session);
}

bool OwnProfileRowShown(
		not_null<::Main::Session*> session,
		const QString &key) {
	for (const auto &entry : Current(Menu::Profile, session)) {
		if (entry.key == key) {
			return entry.enabled;
		}
	}
	return true;
}

void Apply(not_null<::Ui::VerticalLayout*> container, Menu menu) {
	ApplyOrder(container, menu, nullptr);
}

void ApplyOwnProfileOrder(
		not_null<::Ui::VerticalLayout*> container,
		not_null<::Main::Session*> session) {
	ApplyOrder(container, Menu::Profile, session);
}

} // namespace Entiny::MenuOrder
