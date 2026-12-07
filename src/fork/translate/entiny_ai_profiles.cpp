#include "entiny/translate/entiny_ai_profiles.h"

#include "entiny/vault/entiny_vault_file.h"
#include "lang/lang_keys.h"
#include "ui/boxes/single_choice_box.h"
#include "ui/layers/generic_box.h"
#include "ui/widgets/buttons.h"
#include "ui/widgets/checkbox.h"
#include "ui/widgets/fields/input_field.h"
#include "ui/widgets/fields/password_input.h"
#include "ui/widgets/labels.h"
#include "window/window_session_controller.h"
#include "styles/style_layers.h"
#include "styles/style_widgets.h"

#include <QtCore/QUrl>

#include <array>
#include <map>

namespace Entiny::AiProfiles {
namespace {

constexpr auto kMaxProfiles = 8;
constexpr auto kTasks = 3;

struct Profile {
	QString name;
	QString endpoint;
	QString model;
	QString key;
};

struct Store {
	explicit Store(not_null<Main::Session*> session)
	: file(session, u"ai_profiles"_q, [this](QDataStream &stream) {
		stream << quint32(1) << quint32(profiles.size());
		for (const auto &[id, profile] : profiles) {
			stream << id << profile.name << profile.endpoint << profile.model << profile.key;
		}
		for (const auto id : tasks) {
			stream << id;
		}
	}) {
		auto stream = QDataStream(file.read());
		stream.setVersion(QDataStream::Qt_5_1);
		auto version = quint32();
		auto count = quint32();
		stream >> version >> count;
		if (version != 1 || count > kMaxProfiles) {
			return;
		}
		for (auto i = quint32(); i != count; ++i) {
			auto id = quint32();
			auto profile = Profile();
			stream >> id >> profile.name >> profile.endpoint >> profile.model >> profile.key;
			if (stream.status() != QDataStream::Ok || !id) {
				return;
			}
			profiles.emplace(id, std::move(profile));
		}
		for (auto &id : tasks) {
			auto value = quint32();
			stream >> value;
			id = profiles.contains(value) ? value : 0;
		}
	}

	void save() {
		file.save();
	}

	std::map<quint32, Profile> profiles;
	std::array<quint32, kTasks> tasks{};
	Vault::File file;
};

void Editor(
		not_null<Ui::GenericBox*> box,
		not_null<Window::SessionController*> controller,
		quint32 id) {
	const auto session = &controller->session();
	auto &store = Vault::ForSession<Store>(session);
	const auto i = store.profiles.find(id);
	if (id && i == store.profiles.end()) {
		box->closeBox();
		return;
	}
	box->setTitle(tr::lng_entiny_ai_profiles());
	box->setWidth(st::boxWideWidth);
	const auto &profile = id ? i->second : Profile();
	const auto field = [&](rpl::producer<QString> title, const QString &text, int limit) {
		const auto result = box->addRow(object_ptr<Ui::InputField>(
			box, st::defaultInputField, std::move(title), text));
		result->setMaxLength(limit);
		return result;
	};
	const auto name = field(tr::lng_entiny_ai_profile_name(), profile.name, 64);
	const auto address = field(tr::lng_entiny_ai_profile_url(), profile.endpoint, 2048);
	const auto model = field(tr::lng_entiny_ai_profile_model(), profile.model, 128);
	auto keyRow = object_ptr<Ui::RpWidget>(box);
	const auto key = new Ui::PasswordInput(
		keyRow.get(), st::defaultInputField, tr::lng_entiny_ai_profile_key());
	key->setMaxLength(4096);
	const auto keyHeight = key->height();
	keyRow->resize(0, keyHeight);
	keyRow->widthValue() | rpl::on_next([=](int width) {
		key->resize(width, keyHeight);
	}, keyRow->lifetime());
	box->addRow(std::move(keyRow));
	const auto removeKey = profile.key.isEmpty() ? nullptr
		: box->addRow(object_ptr<Ui::Checkbox>(box, tr::lng_entiny_ai_profile_remove_key()));
	if (removeKey) {
		removeKey->checkedValue() | rpl::on_next([=](bool checked) {
			key->setEnabled(!checked);
		}, key->lifetime());
	}
	box->addButton(tr::lng_settings_save(), [=] {
		auto &store = Vault::ForSession<Store>(session);
		const auto existing = store.profiles.find(id);
		if (id && existing == store.profiles.end()) {
			box->closeBox();
			return;
		}
		auto result = Profile{
			.name = name->getLastText().trimmed(),
			.endpoint = address->getLastText().trimmed(),
			.model = model->getLastText().trimmed(),
			.key = key->getLastText().trimmed(),
		};
		const auto url = QUrl(result.endpoint, QUrl::StrictMode);
		if (!url.isValid() || url.scheme() != u"https"_q || url.host().isEmpty()
			|| !url.userInfo().isEmpty() || url.hasFragment() || url.hasQuery()) {
			address->showError();
			return;
		}
		if (result.name.isEmpty() || result.model.isEmpty() || result.key.size() > 4096) {
			controller->showToast(tr::lng_entiny_ai_profile_invalid(tr::now));
			return;
		}
		if (id) {
			if (removeKey && removeKey->checked()) {
				result.key.clear();
			} else if (result.key.isEmpty()) {
				result.key = existing->second.key;
			}
			existing->second = std::move(result);
		} else {
			if (store.profiles.size() >= kMaxProfiles) {
				return;
			}
			auto available = quint32(1);
			while (store.profiles.contains(available)) {
				++available;
			}
			store.profiles.emplace(available, std::move(result));
		}
		store.file.changed();
		store.file.save();
		box->closeBox();
	});
	if (id) {
		box->addLeftButton(tr::lng_entiny_ai_profile_delete(), [=] {
			auto &store = Vault::ForSession<Store>(session);
			store.profiles.erase(id);
			for (auto &assigned : store.tasks) {
				if (assigned == id) {
					assigned = 0;
				}
			}
			store.file.changed();
			store.file.save();
			box->closeBox();
		});
	}
	box->addButton(tr::lng_cancel(), [=] { box->closeBox(); });
}

void ChooseForTask(
		not_null<Ui::GenericBox*> box,
		not_null<Main::Session*> session,
		int task,
		tr::phrase<> label) {
	auto options = std::vector<QString>{ tr::lng_entiny_ai_profile_none(tr::now) };
	auto ids = std::vector<quint32>{ 0 };
	auto initial = 0;
	const auto &store = Vault::ForSession<Store>(session);
	for (const auto &[id, profile] : store.profiles) {
		if (store.tasks[task] == id) {
			initial = int(ids.size());
		}
		ids.push_back(id);
		options.push_back(profile.name);
	}
	SingleChoiceBox(box, {
		.title = label(),
		.options = std::move(options),
		.initialSelection = initial,
		.callback = [=](int index) {
			auto &store = Vault::ForSession<Store>(session);
			const auto id = ids[index];
			if (!id || store.profiles.contains(id)) {
				store.tasks[task] = id;
				store.file.changed();
				store.file.save();
			}
		},
	});
}

} // namespace

void Show(
		not_null<Ui::GenericBox*> box,
		not_null<Window::SessionController*> controller) {
	const auto session = &controller->session();
	const auto &store = Vault::ForSession<Store>(session);
	box->setTitle(tr::lng_entiny_ai_profiles());
	box->setWidth(st::boxWideWidth);
	box->addRow(object_ptr<Ui::FlatLabel>(
		box, tr::lng_entiny_ai_profile_setup_only(), st::boxLabel));
	for (const auto &[id, profile] : store.profiles) {
		const auto button = box->addRow(object_ptr<Ui::LinkButton>(box, profile.name));
		button->setClickedCallback([=] {
			box->closeBox();
			controller->show(Box(Editor, controller, id));
		});
	}
	const auto labels = std::array<tr::phrase<>, kTasks>{
		tr::lng_entiny_ai_task_translate,
		tr::lng_entiny_ai_task_compose,
		tr::lng_entiny_ai_task_transcribe,
	};
	for (auto task = 0; task != kTasks; ++task) {
		const auto label = labels[task];
		const auto selected = store.profiles.find(store.tasks[task]);
		const auto button = box->addRow(object_ptr<Ui::LinkButton>(
			box, label(tr::now) + u": "_q + (selected == store.profiles.end()
				? tr::lng_entiny_ai_profile_none(tr::now)
				: selected->second.name)));
		button->setClickedCallback([=] {
			box->closeBox();
			controller->show(Box(ChooseForTask, session, task, label));
		});
	}
	if (store.profiles.size() < kMaxProfiles) {
		box->addLeftButton(tr::lng_entiny_ai_profile_new(), [=] {
			box->closeBox();
			controller->show(Box(Editor, controller, quint32(0)));
		});
	}
	box->addButton(tr::lng_close(), [=] { box->closeBox(); });
}

} // namespace Entiny::AiProfiles
