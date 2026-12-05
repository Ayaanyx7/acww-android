#include <SDL.h>
#include <time.h>
#include <string>

#ifndef TIME_UTC
#define TIME_UTC 1
#endif

extern "C" int timespec_get(struct timespec* ts, int base) {
    if (base != TIME_UTC || !ts) return 0;
    return clock_gettime(CLOCK_REALTIME, ts) == 0 ? base : 0;
}

extern "C" int acww_main(int argc, char** argv);

extern "C" int SDL_main(int argc, char* argv[]) {
    const char* extPath = SDL_AndroidGetExternalStoragePath();
    std::string romPath = std::string(extPath ? extPath : "/sdcard") + "/game.nds";

    char* args[] = {
        const_cast<char*>("acww"),
        const_cast<char*>(romPath.c_str()),
        nullptr
    };

    return acww_main(2, args);
}
