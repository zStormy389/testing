#include "../src/filter.hpp"
#include <cassert>
#include <vector>
int main() {
    using namespace fresh;
    for (bool z : {false,true}) for (bool d : {false,true}) {
        auto mode = fromChecks(z,d);
        assert(zeroChecked(mode)==z && downloadChecked(mode)==d);
        assert(checkboxMode(static_cast<int>(mode))==mode);
        for (bool p : {false,true}) for (bool l : {false,true}) {
            assert(matches(mode,p,l)==((!z||!p)&&(!d||!l)));
        }
    }
    assert(checkboxMode(3)==Mode::All);
    assert(checkboxMode(-1)==Mode::All);
    assert(checkboxMode(99)==Mode::All);
    // Filtering separate source pages preserves order and never fills gaps.
    struct Row {int id; bool progress; bool downloaded;};
    auto filter = [](std::vector<Row> const& page, Mode mode) {
        std::vector<int> ids;
        for (auto const& row : page)
            if (matches(mode,row.progress,row.downloaded)) ids.push_back(row.id);
        return ids;
    };
    const std::vector<Row> first{{1,true,true},{2,false,false},{3,true,false}};
    const std::vector<Row> second{{4,false,true},{5,false,false}};
    assert((filter(first,Mode::Both)==std::vector<int>{2}));
    assert((filter(second,Mode::Both)==std::vector<int>{5}));
    assert(filter(first,Mode::All).size()==3);
    assert(filter({{1,true,true}},Mode::Both).empty());
}
