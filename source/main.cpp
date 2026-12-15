#include <switch.h>

#include "app.hpp"
#include "updater.hpp"

#include "log.hpp"
#include "thread.hpp"

int main(int argc, char** argv) {
    if (argc > 0) updaterSetSelfPath(argv[0]);
    // Blocking socket calls each hold one of these sessions. With the default 3, tracker requests (up to
    // 8 s each) left the torrent engine, the catalogs and the artwork waiting in line: frozen screens
    // and rows that never load. 16 is the libnx maximum; more buffers serve the torrent peers.
    SocketInitConfig sock = *socketGetDefaultInitConfig();
    sock.num_bsd_sessions = 16;
    sock.sb_efficiency = 8;
    socketInitialize(&sock);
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
        svcExitProcess();
    }

    romfsExit();
    plExit();
    return 0;  // no socketExit(): see App::shutdown
}
