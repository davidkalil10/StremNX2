#include <switch.h>

#include "app.hpp"
#include "updater.hpp"

#include "log.hpp"
#include "thread.hpp"

int main(int argc, char** argv) {
    if (argc > 0) updaterSetSelfPath(argv[0]);
    socketInitializeDefault();
    nxlinkStdio();  // logs to the PC when launched with `nxlink -s`
    plInitialize(PlServiceType_User);
    romfsInit();  // romfs:/logo.png

    {
        App app;
        if (app.init()) app.run();
        app.shutdown();
    }

    if (g_liveThreads.load() > 0) {
        // A thread would not stop (stuck in a blocking call). Returning to the loader would crash the
        // next NRO, so end the whole process instead, as closing the software from HOME does.
        romfsExit();
        plExit();
        socketExit();
        svcExitProcess();
    }

    romfsExit();
    plExit();
    socketExit();
    return 0;
}
