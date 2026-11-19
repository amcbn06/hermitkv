#include <unistd.h>
#include <fcntl.h>
#include <cstdio>
#include <string>
#include "common/check.h"
#include "common/fd.h"

int main(int argc, char* argv[]) {
    for (int i = 0; i < argc; ++i) {
        printf("argv[%d] = %s\n", i, argv[i]);
    }

    try {
        Fd f { check(open("/dev/null", O_RDONLY), "open /dev/null") };
        std::string msg = "random message";
        check(write(f.get(), msg.c_str(), msg.size()), "write /dev/null");
    }
    catch (const std::system_error& e) {
        fprintf(stderr, "error: %s\n", e.what());
    }

    return 0;
}
