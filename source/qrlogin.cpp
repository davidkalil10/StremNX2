// QR account sign-in, adapted from the flow used by Stremio's TV apps (and NX-torrent-player):
// the link service hands out a short code plus a QR image, and the user approves it on a phone that is
// already signed in to Stremio. Polling the code then returns the account's authKey.

#include <chrono>
#include <cstdint>

#include "log.hpp"
#include "screens.hpp"
#include "stremio.hpp"

namespace {

struct LinkResult {
    bool ok = false;
    std::string code, link, qrUrl, error;
};

struct PollResult {
    bool ok = false;
    std::string authKey, error;
};

class QrLoginScreen : public Screen {
    Task<LinkResult> linkTask;
    Task<PollResult> pollTask;

    std::string code, qrUrl, status = "Getting a code...";
    bool loadingLink = false, waiting = false, statusIsError = false;
    uint32_t nextPollAt = 0, retryAt = 0;
    std::chrono::steady_clock::time_point born;

    static constexpr uint32_t kPollMs = 3000;
    static constexpr int kLifetimeSec = 240;  // codes live about 5 minutes; renew early

    void requestCode() {
        pollTask.cancel();
        loadingLink = true;
        waiting = false;
        statusIsError = false;
        status = "Getting a code...";
        code.clear();
        qrUrl.clear();
        retryAt = 0;
        linkTask.start([]() {
            LinkResult r;
            r.ok = apiCreateLinkCode(r.code, r.link, r.qrUrl, r.error);
            return r;
        });
    }

public:
    QrLoginScreen() { requestCode(); }

    void update(App& app) override {
        const uint32_t now = SDL_GetTicks();

        if (linkTask.ready()) {
            LinkResult r = linkTask.take();
            loadingLink = false;
            if (r.ok) {
                code = r.code;
                qrUrl = r.qrUrl;
                born = std::chrono::steady_clock::now();
                waiting = true;
                statusIsError = false;
                status = "Waiting for your phone...";
                nextPollAt = now + kPollMs;
                logMsg("qr: link code %s created", code.c_str());
            } else {
                waiting = false;
                statusIsError = true;
                status = "Could not get a code: " + r.error;
                retryAt = now + 5000;
                logMsg("qr: could not get a link code: %s", r.error.c_str());
            }
        }

        if (!loadingLink && !waiting && retryAt && (int32_t)(now - retryAt) >= 0) {
            retryAt = 0;
            requestCode();
        }

        if (pollTask.ready()) {
            PollResult r = pollTask.take();
            if (r.ok && !r.authKey.empty()) {
                logMsg("qr: login approved");
                app.cfg.authKey = r.authKey;
                app.cfg.email.clear();
                app.cfg.save();
                app.reloadAddons();
                app.fetchAccountEmail();
                app.toast("Logged in! Loading your addons and library...");
                app.pop();
                return;
            }
            nextPollAt = now + kPollMs;
        }

        if (waiting) {
            auto age = std::chrono::steady_clock::now() - born;
            if (age > std::chrono::seconds(kLifetimeSec)) {
                requestCode();
            } else if (!pollTask.active() && (int32_t)(now - nextPollAt) >= 0) {
                std::string c = code;
                pollTask.start([c]() {
                    PollResult r;
                    r.ok = apiReadLinkCode(c, r.authKey, r.error);
                    return r;
                });
            }
        }

        const Input& in = app.in;
        int id = 0, a = 0, b = 0;
        bool tap = app.tapped(id, a, b);
        if (in.pressed(K_B) || (tap && id == kHitBack)) {
            app.pop();
            return;
        }
        if (in.pressed(K_A) && !loadingLink) requestCode();
    }

    void draw(App& app) override {
        Gfx& g = app.gfx;
        g.clear(col::bg);

        g.text("Sign in with a QR code", 60, 36, 32, col::text);
        drawBackButton(app);

        const int cardW = 680, cardH = 540, cx = (W - cardW) / 2, cy = 90;
        g.roundRect(cx, cy, cardW, cardH, 20, col::card.alpha(225));
        g.roundOutline(cx, cy, cardW, cardH, 20, 1, col::white.alpha(30));

        g.text("Scan with a phone signed in to Stremio", W / 2, cy + 22, 24, col::text, cardW - 60, AlignCenter);

        const int qrSize = 300, qx = (W - qrSize) / 2, qy = cy + 68;
        g.roundRect(qx - 10, qy - 10, qrSize + 20, qrSize + 20, 12, col::white);
        Uint8 fade = 255;
        SDL_Texture* tex = qrUrl.empty() ? nullptr : g.image(qrUrl, &fade);
        if (tex)
            g.drawTexNearest(tex, qx, qy, qrSize, qrSize, fade);
        else if (loadingLink || waiting)
            app.drawSpinner(qx + qrSize / 2, qy + qrSize / 2, 22);
        else
            g.text("QR unavailable", qx + qrSize / 2, qy + qrSize / 2 - 10, 18, col::faint, qrSize - 20, AlignCenter);

        g.text("Or open link.stremio.com and enter this code:", W / 2, qy + qrSize + 22, 18, col::dim,
               cardW - 60, AlignCenter);
        g.text(code.empty() ? "...." : code, W / 2, qy + qrSize + 50, 46, col::accentLight, cardW - 60,
               AlignCenter);
        g.text(status, W / 2, cy + cardH - 42, 17, statusIsError ? col::error : col::dim, cardW - 60, AlignCenter);

        app.drawFooter("A New code   B Cancel");
    }
};

}  // namespace

std::unique_ptr<Screen> makeQrLoginScreen() {
    return std::make_unique<QrLoginScreen>();
}
