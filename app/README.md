# Android app

`cLOVER-app-*.apk` is the app, signed and ready to install. `cLOVER-app/` is its source.

The app is a thin shell around the page the machine serves. It finds the machine on your network, remembers the address, and holds the microphone permission. That last part is the reason it exists: a browser won't let a page on a plain `http://` address use the microphone, and the Music tab needs one. Everything else works the same in a browser.

## Installing

1. Download the APK on the phone, from this folder or from the Install button the machine's page shows on Android.
2. Open it. If Android says installs from this source are blocked, tap Settings, turn on Allow from this source, go back and tap Install.
3. Open cLOVER from the app drawer and allow the microphone when Music asks for it.

The page inside the app always comes from the machine, so firmware updates reach it without updating the app. When a newer app is published here, Check for updates in the account menu offers it.

Not yet in the app: the script browser and player that Scene has on a computer. The app's Scene tab still has the older reader for trainer videos with a motion bar.

Building it yourself is covered in [cLOVER-app/README.md](cLOVER-app/README.md).
