# M13 - Discord status ("Listening to ...")

Owner's request (v1.1): show in Discord what the user is listening to in Semplice.

## How
The Discord desktop app listens on a local named pipe (`discord-ipc-0` ... `discord-ipc-9`). A program connects, introduces
itself with an **application id** and sends `SET_ACTIVITY`. Semplice itself opens no network connection; the Discord app
publishes the status. Frames: int32 opcode, int32 length (little endian), JSON. Opcodes: 0 handshake, 1 frame, 2 close,
3 ping, 4 pong.

- `core/presence/DiscordProtocol` - frames and the activity JSON (pure, tested).
- `platform/DiscordPresence` - the pipe: connect, handshake, send on change, clear on pause / stop / switch-off, retry.
- Settings -> Integrations: a switch, **off by default**, applied at once.

Sent: track title, artists, album, start / end time, the word "Listening". Never file names or paths.
Sent again only when the track, the play state or the position (a jump of more than 2 s) changes, at most every 4 s
(Discord limits the rate). While paused or stopped the status is cleared.

## Needs from the owner
Done: the owner created the application (id 1578095814692048926, in `kDiscordApplicationId`, `ui/SettingsVm.cpp`). An art asset named `semplice`
uploaded there (Rich Presence -> Art Assets) is used as the picture. Album covers cannot be shown: Discord takes only
uploaded assets or pictures at public web addresses, and the covers are local files.

To try another application, `settings.ini` may carry `[ui] discord\applicationId=...`.
