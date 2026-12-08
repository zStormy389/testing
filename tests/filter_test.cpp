#include "../src/filter.hpp"
#include <cassert>
#include <initializer_list>
int main() {
    using fresh::Mode;
    for (bool p : {false, true}) for (bool d : {false, true}) {
        assert(fresh::matches(Mode::All, p, d));
        assert(fresh::matches(Mode::ZeroProgress, p, d) == !p);
        assert(fresh::matches(Mode::NotDownloaded, p, d) == !d);
        assert(fresh::matches(Mode::Either, p, d) == (!p || !d));
        assert(fresh::matches(Mode::Both, p, d) == (!p && !d));
    }
    assert(fresh::next(Mode::Both) == Mode::All);
    assert(fresh::fromInt(-1) == Mode::All);
    assert(fresh::fromInt(5) == Mode::All);
}
