#include <SDL.h>
#include <android/log.h>
#include <sys/stat.h>
#include <unistd.h>
#include <pthread.h>
#include <stdio.h>
#include <time.h>
#include <string>

#ifndef TIME_UTC
#define TIME_UTC 1
#endif

extern "C" int timespec_get(struct timespec* ts, int base) {
    if (base != TIME_UTC || !ts) return 0;
    return clock_gettime(CLOCK_REALTIME, ts) == 0 ? base : 0;
}

extern "C" {
    char* gAndroidCoroArena = nullptr;
    size_t gAndroidCoroArenaSize = 0;
}

static int pfd[2];
static void* log_thread(void*) {
    ssize_t rdsz;
    char buf[512];
    while ((rdsz = read(pfd[0], buf, sizeof(buf) - 1)) > 0) {
        buf[rdsz] = '\0';
        __android_log_write(ANDROID_LOG_INFO, "ACWW", buf);
    }
    return nullptr;
}

static void start_log_redirect() {
    setvbuf(stdout, nullptr, _IONBF, 0);
    setvbuf(stderr, nullptr, _IONBF, 0);
    pipe(pfd);
    dup2(pfd[1], 1);
    dup2(pfd[1], 2);
    pthread_t thr;
    pthread_create(&thr, nullptr, log_thread, nullptr);
    pthread_detach(thr);
}

extern "C" int acww_main(int argc, char** argv);

extern "C" int SDL_main(int argc, char* argv[]) {
    start_log_redirect();

    // Prevent SDL2 Android HIDAPI USB polling error while keeping normal Bluetooth/USB controllers working
    SDL_SetHint(SDL_HINT_JOYSTICK_HIDAPI, "0");

    // volatile prevents Clang from dead-store optimizing away the 6 MB stack reservation inside SDLThread
    alignas(16) volatile char coroArena[6 * 1024 * 1024];
    coroArena[0] = 0;
    gAndroidCoroArena = const_cast<char*>(coroArena);
    gAndroidCoroArenaSize = sizeof(coroArena);

    mkdir("/sdcard/ACWW", 0777);
    std::string romPath = "/sdcard/ACWW/game.nds";

    FILE* f = fopen(romPath.c_str(), "rb");
    if (f) {
        fclose(f);
    } else {
        const char* extPath = SDL_AndroidGetExternalStoragePath();
        if (extPath) {
            romPath = std::string(extPath) + "/game.nds";
        }
    }

    __android_log_print(ANDROID_LOG_INFO, "ACWW", "Launching with ROM: %s", romPath.c_str());

    char* args[] = {
        const_cast<char*>("acww"),
        const_cast<char*>(romPath.c_str()),
        nullptr
    };

    return acww_main(2, args);
}
