# CPS1 and CPS1.5 high-score MRAs

The optional MiSTer **High Scores** variants are available for Captain Commando
(Japan 911202, `captcommj`) and Warriors of Fate (Japan 921031, `wofj`). Open
the MiSTer OSD after name entry to write the NVRAM to disk. The core loads it
from the variant's own `.nvm` file on the next launch.

Like CPS2, the variants use revision-specific M68000 ROM hooks and a 4 KiB
score PROM at `$500000–$500FFF`. The save hooks run after the native name
editor finalizes the retained entries. Restore runs after the game's own
ranking initializer. Captain Commando saves its 50 rows and running best.
Warriors of Fate saves the five displayed rows and running best.

The score code uses a separate 93C86 serial port at `$501001`. The first 128
bytes of the 2 KiB NVRAM image are reserved for the original settings device.
To import Warriors of Fate settings, copy the original 128-byte `.nvm` to
the variant's filename. Rankings use a versioned record with a CRC and a
commit marker. A blank or invalid record leaves the game's default rankings.

Loading a save state leaves the score EEPROM intact. When the next name
entry finishes, the game merges the retained results with any eligible
rankings recorded after that snapshot. A snapshot requested during a score
transaction waits for the transaction to finish.

Generate the standard and optional MiSTer MRAs with the checked-in patches
and score binaries.

```sh
source ./setprj.sh
jtframe mra cps1 cps15 --skipROM --skipPocket
```

To regenerate the patch and binary for either revision, install GNU
`m68k-linux-gnu` binutils and provide the MAME ROM archives.

```sh
jtframe mra cps1 --patch --skipROM --skipPocket --setname captcommj --path /path/to/mame/roms
jtframe mra cps15 --patch --skipROM --skipPocket --setname wofj --path /path/to/mame/roms
```

JTFRAME checks the program ROM layout, archive member hashes and the
instructions at each hook before regenerating the variant assets.
