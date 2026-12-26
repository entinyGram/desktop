#include "entiny/proxy/entiny_proxy_list_menu.h"

#include "boxes/connection_box.h"
#include "entiny/config/entiny_config.h"
#include "lang/lang_keys.h"
#include "styles/style_menu_icons.h"
#include "ui/boxes/single_choice_box.h"
#include "ui/layers/generic_box.h"
#include "ui/layers/show.h"
#include "ui/widgets/menu/menu_add_action_callback.h"
#include "ui/widgets/menu/menu_add_action_callback_factory.h"
#include "ui/widgets/popup_menu.h"

#include <vector>

namespace Entiny::ProxyListMenu {

void Fill(
		not_null<ProxiesBoxController*> controller,
		not_null<Ui::PopupMenu*> menu,
		std::shared_ptr<Ui::Show> show) {
	if (!Config::ProxyListMenu.current()) {
		return;
	}
	const auto addAction = Ui::Menu::CreateAddActionCallback(menu);
	addAction({
		.text = tr::lng_entiny_proxy_sort(tr::now),
		.handler = [=] {
			show->showBox(Box([=](not_null<Ui::GenericBox*> box) {
				const auto options = box->lifetime().make_state<std::vector<QString>>(
					std::vector<QString>{
						tr::lng_entiny_proxy_sort_ping(tr::now),
						tr::lng_entiny_proxy_sort_added(tr::now),
					});
				SingleChoiceBox(box, {
					.title = tr::lng_entiny_proxy_sort(),
					.options = *options,
					.initialSelection = Config::ProxySortByPing.current() ? 0 : 1,
					.callback = [=](int chosen) {
						Config::ProxySortByPing.set(chosen == 0);
						controller->entinySortProxies(chosen == 0);
					},
				});
			}));
		},
		.icon = &st::menuIconOrderPrice,
	});
	addAction({
		.text = tr::lng_entiny_proxy_check_all(tr::now),
		.handler = [=] { controller->entinyCheckAllProxies(); },
		.icon = &st::menuIconRestore,
	});
	addAction({
		.text = tr::lng_entiny_proxy_copy_all(tr::now),
		.handler = [=] { controller->shareItems(); },
		.icon = &st::menuIconCopy,
	});
}

} // namespace Entiny::ProxyListMenu
