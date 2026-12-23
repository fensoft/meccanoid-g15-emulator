#include <cassert>
#include <cstdio>
#include "../src/join.h"

int main(){
    Join j;
    assert(!j.submit("", "12345678", 0));
    assert(!j.submit("wifi", "123", 0));
    assert(!j.submit("123456789012345678901234567890123", "12345678", 0));
    assert(j.submit("Living room + ☀", "a&b=c+# ", 1));
    assert(!j.submit("other", "12345678", 2));
    assert(j.tick(2,true)==Action::Wait); // old association still up
    assert(j.tick(301,true)==Action::Connect);
    assert(j.tick(500,false)==Action::Wait);
    assert(!j.saved.ssid[0]);
    assert(j.tick(900,true)==Action::Save);
    assert(!strcmp(j.saved.ssid,"Living room + ☀"));
    assert(j.tick(90899,true)==Action::Wait);
    assert(j.tick(90900,true)==Action::CloseAP);
    assert(j.tick(90901,true)==Action::Wait);
    assert(j.tick(91000,false)==Action::Reconnect);
    assert(j.tick(91001,false)==Action::Wait);
    assert(j.tick(121000,false)==Action::Reconnect);
    assert(j.submit("Bad", "12345678", 121001));
    assert(j.tick(121301,false)==Action::Connect);
    assert(j.tick(141301,false)==Action::Failed);
    assert(!strcmp(j.saved.ssid,"Living room + ☀") && !j.pending.ssid[0]);
    assert(j.tick(141302,true)==Action::Online);
    assert(j.failed);
    Join empty;
    assert(empty.tick(100000,false)==Action::Wait);
    assert(empty.submit("Open", "", 0xffffff00u));
    assert(empty.tick(44,false)==Action::Connect);
    assert(empty.tick(20044,false)==Action::Failed);
    assert(empty.tick(70000,false)==Action::Wait);
    puts("Wi-Fi transitions: OK");
}
