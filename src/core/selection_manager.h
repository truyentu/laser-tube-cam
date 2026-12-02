#pragma once

#include <set>
#include <vector>
#include <algorithm>

namespace ltc {

// Manages multi-select feature state.
// Pure data — no Qt/OCCT dependency.
class SelectionManager {
public:
    // Single select (replaces current selection)
    void select(int featureId);

    // Toggle: if selected → deselect, if not → select
    void toggle(int featureId);

    // Deselect one
    void deselect(int featureId);

    // Clear all
    void clear();

    // Select all features in the given ID list
    void selectAll(const std::vector<int>& featureIds);

    // Deselect all features in the given ID list
    void deselectAll(const std::vector<int>& featureIds);

    // Reverse: selected→deselected, deselected→selected (within featureIds scope)
    void reverse(const std::vector<int>& featureIds);

    // Queries
    bool isSelected(int featureId) const;
    int count() const;
    bool empty() const;
    const std::set<int>& selectedIds() const;

private:
    std::set<int> selected_;
};

} // namespace ltc
