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
    for (bool z : {false, true}) for (bool d : {false, true}) {
        auto mode = fresh::fromChecks(z, d);
        assert(fresh::zeroChecked(mode) == z);
        assert(fresh::downloadChecked(mode) == d);
        for (bool progress : {false, true}) for (bool downloaded : {false, true})
            assert(fresh::matches(mode, progress, downloaded) == ((!z || !progress) && (!d || !downloaded)));
    }
    assert(fresh::checkboxMode(3) == Mode::All);
    assert(fresh::timedCategory(42) == 0);
    assert(fresh::timedCategory(100042) == 1);
    assert(fresh::timedCategory(200042) == 2);
    assert(fresh::timedCategory(0) == -1);
    assert(fresh::next(Mode::Both) == Mode::All);
    assert(fresh::fromInt(-1) == Mode::All);
    assert(fresh::fromInt(5) == Mode::All);
    assert(fresh::replayMatches(" motion ", "Motion24", 123, 456));
    assert(fresh::replayMatches("123", "Motion24", 123, 456));
    assert(fresh::replayMatches("#456", "Motion24", 123, 100456));
    assert(!fresh::replayMatches("#24", "Motion24", 123, 456));
    assert(!fresh::replayMatches("unrelated", "Motion24", 123, 456));
    assert(fresh::parseTotal("37936:0:10") == 37936);
    assert(fresh::parseTotal("invalid") == 0);
    assert(fresh::parseTotal("") == 0);
    fresh::Paging p;
    assert(p.beginKey("page-0"));
    assert(!p.beginKey("page-0"));
    assert(p.beginKey("page-1"));
    p.cancelKey("page-1");
    assert(p.beginKey("page-1"));
    assert(p.acceptPage("1:0;2:0;"));
    assert(!p.acceptPage("1:0;2:0;"));
    assert(p.acceptPage("2:0;3:0;"));
    assert(p.shouldScan(0));
    for (int i = 0; i < fresh::batchLimit; ++i) p.consumed(10, 37936);
    assert(!p.shouldScan(3) && !p.exhausted && p.hasNext(3));
    assert(p.shouldScan(3, fresh::replayBatchLimit));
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
