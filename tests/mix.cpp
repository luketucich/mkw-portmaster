#include "rgsp_connect.hpp"
#include <cassert>
#include <sstream>

int main() {
    using namespace rgsp;
    using namespace starlet::host;
    std::istringstream spans("101 105\n110 114\n");
    auto regions = read_regions(spans);
    std::string data(13,'x');
    filter(regions,103,data.data(),data.size());
    for (unsigned i=0; i<data.size(); ++i) assert(data[i]==((i<2 || (i>=7&&i<11)) ? 0 : 'x'));
    std::istringstream invalid("109 111\n110 117\n");
    assert(read_regions(invalid).empty());
    Chords c;
    Gamepad p;
    p.connected = true;
    for (auto pair : {std::pair{Input::right_shoulder,SIGUSR1},std::pair{Input::left_shoulder,SIGUSR2},
                      std::pair{Input::north,SIGHUP}}) {
        p.buttons=bit(Input::guide)|bit(pair.first)|bit(Input::east);
        assert(c.consume(p)==pair.second && p.buttons==(bit(Input::guide)|bit(Input::east)));
        p.buttons |= bit(pair.first);
        assert(c.consume(p)==0);
        p.buttons=bit(pair.first);
        assert(c.consume(p)==0 && p.buttons==0);
        c.consume(p);
    }
    p.buttons=bit(Input::guide)|bit(Input::west);
    c.consume(p);
    assert(quiet.load() && ! (p.buttons & bit(Input::west)));
    assert(marquee("ABCD",340,3)=="BCD");
    assert(marquee("AB",340,3)=="AB");
}
