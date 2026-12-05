#include <SDL.h>
#include <string>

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
