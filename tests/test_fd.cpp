#include <fcntl.h>
#include <cerrno>
#include <unistd.h>
#include <utility>
#include <cstdio>

#include "common/fd.h"
#include "common/test.h"

static bool is_open(int fd) {
    return fcntl(fd, F_GETFD) != -1;
}

static bool is_closed(int fd) {
    return fcntl(fd, F_GETFD) == -1 && errno == EBADF;
}

int main() {
    // 1. Closes on scope exit
    int raw;
    {
        Fd f(open("/dev/null", O_RDONLY));
        raw = f.get();
        CHECK(f.valid());
        CHECK(is_open(raw));
    }
    CHECK(is_closed(raw));

    // 2. Move construction transfers ownership
    {
        Fd a(open("/dev/null", O_RDONLY));
        raw = a.get();
        {
            Fd b(std::move(a));
            CHECK(!a.valid()); // source emptied
            CHECK(b.get() == raw); // fd transfered
            CHECK(is_open(raw)); // fd not closed by move
        }
        CHECK(is_closed(raw)); // closed once, when b destructs
    } // a's destructor must not close anything

    // 3. Move assignment closes the old fd, adopts the new one
    {
        Fd a(open("/dev/null", O_RDONLY));
        Fd b(open("/dev/null", O_RDONLY));
        int a_raw = a.get();
        int b_raw = b.get();
        a = std::move(b);
        CHECK(is_closed(a_raw)); // a's old fd released
        CHECK(is_open(b_raw)); // b's old fd still open
        CHECK(a.get() == b_raw); // a's new fd is b's old fd 
        CHECK(!b.valid()); // b no longer valid
    }

    // 4. reset(same fd) is a no-op
    {
        Fd f(open("/dev/null", O_RDONLY));
        raw = f.get();
        f.reset(raw); // nothing should happen
        CHECK(is_open(raw));
        CHECK(f.get() == raw);
    }
    CHECK(is_closed(raw));

    // 5. release() gives up ownership without closing
    {
        Fd f(open("/dev/null", O_RDONLY));
        raw = f.release();
        CHECK(!f.valid());
    }
    CHECK(is_open(raw)); // the underlying fd should remain open
    CHECK(close(raw) == 0); // and it should close without errors
    
    if (exit_code_() == 0) {
        fprintf(stdout, "%s: all ok\n", __FILE__);
    }
    return exit_code_();
}
