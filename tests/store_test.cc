#include <cassert>
#include <iostream>
#include "../src/InventoryStore.h"
int main() {
    InventoryStore s;
    auto a = s.create("SKU-1", "Keyboard", 499900, 10);
    assert(a);
    assert(!s.create("SKU-1", "Duplicate", 100, 1));       // SKU unique
    assert(!s.create("SKU-2", "Bad price", -5, 1));          // validation
    Product out{};
    assert(s.adjust(a->id, -3, out) == AdjustResult::Ok && out.stock == 7);
    assert(s.adjust(a->id, -8, out) == AdjustResult::WouldGoNegative);
    assert(s.get(a->id)->stock == 7);                        // unchanged on reject
    assert(s.adjust(999, 1, out) == AdjustResult::NotFound);
    s.create("SKU-3", "Mouse", 99900, 2);
    assert(s.list(5).size() == 1);                           // low-stock filter
    assert(s.totalValueCents() == 499900LL * 7 + 99900LL * 2);
    assert(s.erase(a->id) && !s.get(a->id));
    std::cout << "store_test passed\n";
    return 0;
}
