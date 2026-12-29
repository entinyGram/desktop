#pragma once

#include <utility>
#include <vector>

namespace Entiny {

template <typename Item>
class SelectionRange final {
public:
	SelectionRange(int selected, int limit)
	: _remaining(selected)
	, _capacity(limit - selected) {
	}

	[[nodiscard]] bool done() const {
		return _remaining <= 0 || _capacity < 0;
	}

	void visit(Item item, bool selected, bool eligible) {
		if (done()) {
			return;
		}
		if (selected) {
			_started = true;
			--_remaining;
		} else if (_started && eligible) {
			if (--_capacity >= 0) {
				_items.push_back(item);
			}
		}
	}

	[[nodiscard]] std::vector<Item> take() {
		if (_remaining || _capacity < 0) {
			return {};
		}
		return std::move(_items);
	}

private:
	int _remaining;
	int _capacity;
	bool _started = false;
	std::vector<Item> _items;
};

}
