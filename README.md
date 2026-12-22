# CK3 to EU5 Converter

Turn your Crusader Kings III save into a Europa Universalis V mod and keep playing your world in 1337.

**[Download the latest version](https://github.com/flookieMookie/CK3toEU5/releases/latest)** · Windows, 64-bit · Crusader Kings III (1.21 or earlier) + Europa Universalis V 1.4

## How to use it

1. Download the zip from the [releases page](https://github.com/flookieMookie/CK3toEU5/releases) and unzip it anywhere.
2. Run **CK3toEU5Launcher.exe**. If Windows warns you the program isn't signed, click **More info**, then **Run anyway**.
3. Pick your CK3 save. They're in `Documents\Paradox Interactive\Crusader Kings III\save games`.
4. Check the game folders say **Found**.
5. If you want more of your vassals as countries of their own, choose that under **Vassals** (more on that below). **More options...** has the rest, but you can leave all of it alone.
6. Press **Convert**. The mod goes straight into EU5's mod folder.
7. In EU5, click the shield icon on the main menu, enable your mod, and start a new game.

The launcher tells you when a new version is out, and the button in its top right corner switches it to dark mode. It speaks English, French, German, Spanish, Russian and Polish, following your Windows language.

EU5 normally starts on 1 April 1337, so a campaign played to around then fits best, but a save from any date works. You can also have EU5 start on your save's own date, even in 867.

## More options

- **Start date:** 1337, your save's own date, or any date you type in
- **Break up the big empires** into their kingdoms or duchies, all of them or just the ones you pick
- **Who the Holy Roman Empire is**, like Byzantium
- **Who gets China's Mandate of Heaven**
- How cultures, development, cores, tribal confederations and what countries know of the map are worked out

## What carries over

- **Your map:** every realm becomes an EU5 country with its borders, capital, name, rank and flag. Big realms stay in one piece; only vassal kings become subjects
- **The Holy Roman Empire:** it becomes EU5's own, with the emperor's vassals as its princes and the strongest dukes and bishops as electors. If you'd rather have it as one big country, untick it in the launcher
- **China's Mandate of Heaven:** it goes to whoever rules China, or the most of it
- **Your religion and culture:** a country has its ruler's, as in CK3, even when most of its subjects follow something else. Conquer China as an Orthodox emperor and you're still Orthodox
- **Your vassals, if you want them:** the launcher can turn dukes, or every vassal down to the counts, into subject countries too, either everywhere or only in the realms you tick
- **Diplomacy:** wars in progress (with levies raised), alliances, truces, tributaries, tribal confederations, personal unions, cores on land your titles claim but others hold, and rulers' rivals and friends
- **Characters:** rulers with their spouse, children, heir, dynasty and council, with abilities, traits and nicknames from CK3. Dynasties keep their coats of arms, and your country remembers its past rulers
- **Your realm:** treasury, succession law, court language, centralisation from crown or tribal authority, and men-at-arms as a standing army. Developed realms also get the laws and estate privileges EU5 gives its own countries in the same place
- **Treasures:** artifacts like crowns, swords, holy books and tapestries become works of art in your capital
- **The land:** religion and culture of every area (including the cultures your campaign created, and faiths EU5 doesn't have, which become religions of their own), development, and the castles, forts and market villages you built, up to EU5's fort limit
- **Technology** from your development and your culture's era
- **Names in every language** EU5 supports
- **CK3 mods** your save used, if you have them installed. Mods that change the map can't be converted, except More Bookmarks+ and The Fallen Eagle, which are new and barely tested

Places CK3 doesn't cover, like the Americas, keep EU5's normal 1337 setup, and land at the edge of CK3's map goes to whoever took over the rest of its 1337 owner's. Population sizes stay EU5's own.

## Problems?

Open an [issue](https://github.com/flookieMookie/CK3toEU5/issues) with your save's CK3 version and the `log.txt` from the converter's folder.

## About

Built on the [Paradox Game Converters](https://github.com/ParadoxGameConverters/CK3toEU5) CK3toEU5 project, developed further with the help of AI. It isn't made or supported by that team or by Paradox Interactive, so please report problems here, not to them.

MIT licensed. License texts for everything included are in the download's `licenses` folder.

## Building from source
This project uses CMake and can be build using any modern C++ toolchain that supports C++23, though Visual Studio is the most used and tested.

To start, first clone the repository. Then open a terminal window to the location where it was cloned and run the command `git submodule update --init --recursive`. When this has finished, open the folder in your IDE of choice.

There are three CMake configurations: x64 release, x64 debug, and x64 clang-tidy. The last runs a series of static analysis checks on the code base.

The Windows build also produces `CK3toEU5Launcher.exe`, the launcher the releases ship. Work happens on the `beta` branch.

## Checking a conversion
`python tools/validate_output.py <converted mod folder> [<EU5 install folder>]` checks a converted mod against EU5's own definitions: valid UTF-8 and balanced braces in every file, every country, character and dynasty referred to is defined, every localisation key exists in every language, and every ruler trait passes EU5's allow rules. It exits non-zero if it finds a problem.
