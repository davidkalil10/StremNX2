# Changelog

## Unreleased

- **QR sign-in**: log in to Stremio by scanning a QR code (or entering the short code at `link.stremio.com`)
  with a phone that is already signed in (Settings > Account)
- Cleaner exit: background threads, downloads and the image loader are stopped before leaving, so reopening
  the app from hbmenu no longer crashes; the previous log is kept as `log.txt.prev`
- Docked/TV experience: gyro pointer, right stick as D-pad, in-app keyboard, touch timeline scrubbing and
  screen lock in the player
- Manual downloads (press `-` on a torrent), saved torrent metadata, >4 GB files on FAT32, faster torrent
  startup, warm cache and background downloads that yield to browsing
- Manage addons one by one, home sections editor, every catalog type, artwork shapes, remove from history,
  resume by stream id/file, player 5.1 downmix, subtitle style override, light rendering for 4K/HDR,
  dithering option, and network reliability fixes (16 socket sessions, retries, image retry, task fallback)

## 0.3.2 (2026-11-16)

- Fix: debrid streams (Torrentio + Real-Debrid and other `https://` links) failed with "Playback error: loading
  failed". The player's FFmpeg has no HTTPS support, so remote streams are now read through libcurl, with seeking
  and automatic reconnection when the link drops
- **In-app updates**: StremNX checks GitHub for a new version at startup and shows a window to install it. The new
  `.nro` is downloaded, checked and put in place of the old one, then the app restarts into it. Also in
  **Settings > Updates** (check by hand, or turn off the check at startup)

## 0.3.1 (2026-10-19)

- Fix: subtitles from addons often did not show up. OpenSubtitles v3 (the official Stremio subtitles addon) is now
  always available, even when it is not on your account or you are not logged in
- Fix: subtitle files and downloaded videos are passed to the player with a path it always understands
- The player says so when there are no subtitles in your language for a video
- Fix: the app could freeze while a stream was stalled (torrent without peers, slow link). The player no longer
  waits on mpv for its state.
- Fix: the torrent engine could stall waiting for network packets, freezing the screen with it
- Fix: pausing or deleting a download no longer holds the screen
- A watchdog writes to `log.txt` where the app got stuck if it ever freezes for more than 4 seconds

## 0.3.0 beta (2026-10-18)

Tested on hardware; some bugs may remain.

- Watch progress and **My List** synced with the Stremio account
- **Continue Watching** reuses the stream picked last time; X picks another one; falls back to the list if it fails
- **Up next**: automatic next episode with a countdown, choosing the best stream
- Preferred quality (learned or fixed), preferred source, stream filters and sorting
- **Discover** tab (type, catalog, genre)
- Torrent engine: **DHT**, **uTP** fallback, uploading with **Off / Limited / Normal** setting (default: Limited)
- Player: speed, aspect ratio, zoom, volume boost; pauses and reconnects after sleep
- **Touch screen** support
- Subtitles from addons with size, position, style, color and delay settings
- Downloads to the SD card with a Downloads tab (watch offline, pause/resume, delete)

## 0.2.0

- Streaming-service style interface: hero banner, rows, details page, custom player overlay
- Watch history, Continue Watching, recommendations
- Built-in BitTorrent engine (no PC needed)
- New name and icon: StremNX

## 0.1.0

- First version: addon catalogs, search, details, streams, mpv player, Stremio login
