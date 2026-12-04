# cLOVER app (Android)

A minimal shell: a WebView that loads cLOVER's own web app from the machine, finds the machine on the network by its mDNS name (`clover`), remembers the address, and holds the microphone permission that a browser will not grant on a plain `http://` address. Nothing of the page is stored here; the page always comes from the machine, so this app does not go out of date when the firmware does.

* minSdk 26, targetSdk 34, Kotlin, no third party libraries beyond AndroidX.
* The page can detect the app: `window.CloverShell` is set after load and the user agent ends with `CloverShell/1.0`.
* Build: `gradle assembleRelease` with the Android SDK (platform 34, build tools 34) and a `keystore.properties` next to this file (see the private signing folder; not in the repo).

MIT licensed, like the firmware. Copyright (c) 2026 Chloe Rose.
