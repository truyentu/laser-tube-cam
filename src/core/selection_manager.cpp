#include "selection_manager.h"

namespace ltc {

void SelectionManager::select(int featureId) {
    selected_.clear();
    if (featureId >= 0) {
        selected_.insert(featureId);
    }
}

void SelectionManager::toggle(int featureId) {
    auto it = selected_.find(featureId);
    if (it != selected_.end()) {
        selected_.erase(it);
    } else {
        selected_.insert(featureId);
    }
}

void SelectionManager::deselect(int featureId) {
    selected_.erase(featureId);
}

void SelectionManager::clear() {
    selected_.clear();
}

void SelectionManager::selectAll(const std::vector<int>& featureIds) {
    for (int id : featureIds) {
        selected_.insert(id);
    }
}

void SelectionManager::deselectAll(const std::vector<int>& featureIds) {
    for (int id : featureIds) {
        selected_.erase(id);
    }
}

void SelectionManager::reverse(const std::vector<int>& featureIds) {
    for (int id : featureIds) {
        auto it = selected_.find(id);
        if (it != selected_.end()) {
            selected_.erase(it);
        } else {
            selected_.insert(id);
        }
    }
}

bool SelectionManager::isSelected(int featureId) const {
    return selected_.count(featureId) > 0;
}

int SelectionManager::count() const {
    return static_cast<int>(selected_.size());
}

bool SelectionManager::empty() const {
    return selected_.empty();
}

const std::set<int>& SelectionManager::selectedIds() const {
    return selected_;
}

} // namespace ltc
