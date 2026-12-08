#include "../src/filter.hpp"
#include "../src/paging.hpp"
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
    assert(fresh::replayMatches(" motion ", "Motion24", 123, 456));
    assert(fresh::replayMatches("123", "Motion24", 123, 456));
    assert(fresh::replayMatches("#456", "Motion24", 123, 100456));
    assert(!fresh::replayMatches("#24", "Motion24", 123, 456));
    assert(!fresh::replayMatches("unrelated", "Motion24", 123, 456));
    fresh::Paging p;
    assert(p.shouldScan(0));
    for (int i = 0; i < 12; ++i) p.consumed(10, 37936);
    assert(!p.shouldScan(3) && !p.exhausted && p.hasNext(3));
    p.batch = 0;
    assert(p.shouldScan(3));
    assert(p.accept(12));
    assert(!p.accept(12));
    assert(p.accept(12, 100123));
    assert(p.accept(12, 100124));
    assert(p.full(13) && p.hasNext(13));
    ++p.page;
    assert(p.start() == 10 && p.end() == 20 && !p.full(13));
    p.consumed(0, 0);
    assert(p.exhausted && !p.hasNext(13) && !p.shouldScan(13));
    fresh::Paging last;
    last.consumed(10, 13);
    assert(!last.exhausted);
    last.consumed(3, 13);
    assert(last.exhausted);
}
