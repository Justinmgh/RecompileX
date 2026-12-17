# Convert and play a game on your iPhone

RecompileX turns the code of a PS5 game you own into a native iPhone app, right on your phone. Your game files never leave the device, and nothing is uploaded.

> **Status: working, early.** On December 17, 2026 an iPhone converted Dreaming Sarah from its original files offline in 27 minutes and the game was played. So far that is the only game tested, and only some scenes have been played. Expect rough edges, and keep a copy of anything you care about. Prefer a computer? See [Convert a game on a PC](PC-CONVERT.md).

## What you need

- **An iPhone with iOS 18 or newer.** Conversion is heavy work, so a recent iPhone helps: our test phone (A20 Pro) converted Dreaming Sarah in 27 minutes.
- **LiveContainer,** already installed and working on your iPhone. RecompileX apps run inside it.
- **Your own game files, already decrypted:** the game's folder with `eboot.bin` and the `sce_sys` folder inside. RecompileX does not decrypt, download or share games.
- **Two RecompileX files:**
  - **RxProbe** (`RxProbe-unsigned.ipa`), the converter app. *(It will be renamed and get the RecompileX icon soon.)*
  - **The RxPlayer base** (`RxPlayer-unsigned.ipa`), the empty player your game gets built into.

  *Ready-made downloads are not published yet. When they are, they will be on the [Releases page](https://github.com/icbto09/RecompileX/releases).*
- **About 1 GB of free space,** more for bigger games.
- **A charger.** Plug in while converting.

## Step 1: Put your files on the iPhone

1. Open the **Files** app.
2. Copy your game's folder (the one holding `eboot.bin` and `sce_sys`) somewhere easy to find, such as **On My iPhone**.
3. Save `RxPlayer-unsigned.ipa` there too.

## Step 2: Install the converter

1. Open **LiveContainer**.
2. Tap **+** and choose `RxProbe-unsigned.ipa`. LiveContainer signs and installs it.
3. Launch **RxProbe** from LiveContainer.

## Step 3: Convert your game

1. *(Optional, to prove it works offline:)* turn on **Airplane Mode**.
2. In RxProbe, tap **7. Convert Game**.
3. **First** choose your **game's folder**, the one with `eboot.bin` in it.
4. **Then** choose **`RxPlayer-unsigned.ipa`**. An earlier RecompileX game IPA also works here.
5. Within a second RxProbe checks the player file and starts. You'll see the steps scroll by: `unwrap`, `relink`, `translate`, then `compiled 1/35 …` and so on.
6. **Leave RxProbe open** until it finishes. The screen stays on by itself. To stop, tap **7. Convert Game** again.

When it's done, a share sheet opens. Save all three files to Files:

- `RecompileX-Game-….ipa.zip`, the app to install;
- `RecompileX-Game-….ipa`, the same app unzipped;
- `RecompileX-Game-…-convert.json`, a small report. Keep it in case you need help.

## Step 4: Install your game

1. In **LiveContainer**, tap **+** and choose the new `RecompileX-Game-….ipa.zip` (or the `.ipa`).
2. It installs as **RecompileX**. Installing another converted game later replaces this one for now; a game library is planned.

## Step 5: Add the game's data

The app holds the game's code. The game's pictures, sounds and other data go into the app's Documents folder, in a folder named `app0`.

1. In LiveContainer, open the RecompileX app's settings and note its **data folder** name. LiveContainer keeps each app's files in their own folder.
2. In **Files**, go to **On My iPhone › LiveContainer › Data › Application ›** *that folder* **› Documents**.
3. Copy your game's folder there and rename the copy to **`app0`**.

## Step 6: Play

1. Launch **RecompileX** from LiveContainer.
2. Connect a controller (a GameSir G8+ and a DualShock 4 have been tested). On-screen controls are coming.
3. **Foldable iPhones:** if you see a black screen with sound, close the app, then launch it folded in landscape and unfold it afterwards.

## If something goes wrong

- **"Conversion failed: …"** The message says what went wrong. Tap **Copy** (or **Export**) under the buttons to save the whole log.
- **"cannot open … No such file or directory":** pick the files again and restart the conversion.
- **The conversion stopped or the app closed:** start it again. Nothing is half-installed, because a game is only made at the very end.
- **The game says `app0` or `Game.dylib` is missing:** redo Step 5, or reinstall the converted app.
- **Asking for help:** share the RxProbe log, the `-convert.json` report and the game's `Documents/player.log`. They hold no game files.

## Privacy

Everything happens on your phone. RecompileX never uploads your games, and the converted app is for your own use.
