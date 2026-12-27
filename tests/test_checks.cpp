#include "system_checks.h"
#include <cstdio>
#include <cstdlib>
using namespace riff;
static unsigned count;
static void verify(const SystemChecks& s, Gate gate) {
    ++count;
    if (s.gate()!=gate) {std::fprintf(stderr, "Failed setup case %u\n", count); std::exit(1);}
}
int main() {
    SystemChecks s{Mode::none,false,false,true,true,true,false,1,L"4.1.327"};
    verify(s,Gate::ok);
    s.game=Mode::legacy;verify(s,Gate::ok);
    s.receivers=0;verify(s,Gate::ok); // Arming before plugging the receiver in is supported.
    s.receivers=2;verify(s,Gate::multiple);
    s.receivers=1; s.wrong_driver=true;verify(s,Gate::receiver);
    s.wrong_driver=false; s.driver=false;verify(s,Gate::bus);
    s.developer=false;verify(s,Gate::developer);
    s.runtime=false;verify(s,Gate::runtime);
    s.mapper=true;verify(s,Gate::mapper);
    s.game=Mode::native_game;verify(s,Gate::native_game);
    s={Mode::native_game,false,true,true,true,true,false,1,L"4.1.327"};
    verify(s,Gate::native_game);
    std::printf("PASS %u setup cases\n",count);
}
