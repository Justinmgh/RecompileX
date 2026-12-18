# Convert a game on a PC

Prefer to let a computer do the heavy lifting? RecompileX can also convert your game on a **Linux PC** or a **Windows PC** (through WSL). The result is the same app you'd make on the iPhone; you then copy it to the phone and install it with LiveContainer. Your game files stay on your PC and are never uploaded.

> **Status: working.** This is how the first playable Dreaming Sarah build was made. Only Dreaming Sarah has been tested so far. To convert on the phone instead, see [Convert and play a game on your iPhone](IOS-PLAY.md).

## What you need

- **A PC** running **Ubuntu 24.04**, or **Windows 10/11 with WSL 2** and Ubuntu 24.04.
- **Memory:** 8 GB of RAM or more. Each parallel job can use up to about 1.5 GB.
- **Disk:** about 2 GB free.
- **Your own game files, already decrypted:** the game's folder with `eboot.bin` and `sce_sys` inside. RecompileX does not decrypt, download or share games.
- **The RecompileX iOS libraries package.** It holds the player (`RxPlayer-unsigned.ipa`) and the libraries your game links against. *This package is not published yet: the first release on the [Releases page](https://github.com/icbto09/RecompileX/releases) holds only the iPhone apps.*
- **On the iPhone:** LiveContainer, installed and working.

## Step 1: Set up the PC (once)

**Windows only:** open **PowerShell as administrator** and run `wsl --install -d Ubuntu-24.04`, restart if asked, then open **Ubuntu** from the Start menu. Do every step below in that Ubuntu window.

Install the tools:

```bash
sudo apt update
sudo apt install -y clang-18 lld-18 llvm-18 g++ cmake ninja-build python3 zip unzip git
```

Get RecompileX:

```bash
git clone https://github.com/icbto09/RecompileX.git
cd RecompileX
git submodule update --init --recursive --depth 1 3rdparty/zydis
```

Unpack the iOS libraries package into a folder, for example `~/rx-libs`:

```bash
mkdir -p ~/rx-libs
unzip ~/Downloads/<the libraries package>.zip -d ~/rx-libs
```

## Step 2: Put your game on the PC

Copy your game's folder (with `eboot.bin` and `sce_sys`) into your Linux home folder, for example `~/games/Dreaming Sarah`.

**Windows tip:** your Windows drives appear under `/mnt/c/…`, but building is much faster from the Linux side. Copy the folder over:

```bash
mkdir -p ~/games
cp -r "/mnt/c/Users/<you>/Documents/Dreaming Sarah" ~/games/
```

## Step 3: Convert

From the `RecompileX` folder:

```bash
python3 tools/ios/convert_game.py --game ~/games/"Dreaming Sarah" --libs ~/rx-libs --out ~/rx-out
```

- It uses all your processor cores. To save memory, add `--jobs 2`.
- It takes a while: Dreaming Sarah needs about an hour on a 2-core machine, and much less with more cores.
- Running it again later is faster, because unchanged parts are skipped.

When it finishes, `~/rx-out` contains:

- **`<TitleID>.ipa`**, the app to install (for example `PPSA02929.ipa`), or **`RecompileX-Player.ipa`** if your libraries package has a player with the game library;
- `<TitleID>.dylib`, the converted game code by itself.

**Adding a game to your library:** with a libraries package whose player has the game library, add `--player <path to your last RecompileX-Player.ipa>` to put the new game next to the ones you already converted. Without it, the new IPA holds only this game. Older libraries packages make one app per game, as before.

**Windows:** to see the files in File Explorer, open `\\wsl$\Ubuntu-24.04\home\<you>\rx-out`.

## Step 4: Move the app to your iPhone

Copy `<TitleID>.ipa` to the iPhone's **Files** app any way you like: iCloud Drive, a USB cable with the Apple Devices app or Finder, or a file-sharing app.

## Step 5: Install, add the game data, and play

1. In **LiveContainer**, tap **+** and choose the `.ipa`. It installs as **RecompileX**.
2. Add the game's data: in LiveContainer, open the app's settings and note its **data folder**. In **Files**, go to **On My iPhone › LiveContainer › Data › Application ›** *that folder* **› Documents**. Copy your game's folder there and rename the copy to **`app0`**.
3. Launch **RecompileX** and connect a controller.
4. **Foldable iPhones:** if you get a black screen with sound, launch the app folded in landscape, then unfold.

## Troubleshooting

- **`no eboot.bin in …`:** point `--game` at the folder that directly contains `eboot.bin`.
- **A tool such as `clang++-18`, `ld64.lld-18` or `llvm-objdump-18` is not found:** rerun the `apt install` line in Step 1.
- **The PC runs out of memory or freezes:** use `--jobs 2`, or `--jobs 1`.
- **The libraries package has no `RxPlayer-unsigned.ipa`:** you'll get only the `.dylib`. Use a libraries package that includes the player.

## Privacy

Conversion runs entirely on your PC. RecompileX never uploads your games, and the converted app is for your own use.
