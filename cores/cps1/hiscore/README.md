# CPS1 and CPS1.5 high-score MRAs

The optional MiSTer **High Scores** variants are available for these sets.

| Game | ROM sets |
| --- | --- |
| 1941: Counter Attack | `1941`, `1941j`, `1941r1`, `1941u` |
| Adventure Quiz Capcom World 2 | `cworld2j`, `cworld2ja`, `cworld2jb` |
| Cadillacs and Dinosaurs | `dino`, `dinoa`, `dinoj`, `dinou` |
| Captain Commando | `captcomm`, `captcommj`, `captcommjr1`, `captcommr1`, `captcommu` |
| Carrier Air Wing | `cawing`, `cawingj`, `cawingr1`, `cawingu`, `cawingur1` |
| Dynasty Wars | `dynwar`, `dynwara`, `dynwarj`, `dynwarjr` |
| Final Fight | `ffight`, `ffighta`, `ffightj`, `ffightj1`, `ffightj2`, `ffightj3`, `ffightj4`, `ffightu`, `ffightu1`, `ffightua`, `ffightub`, `ffightuc` |
| Forgotten Worlds / Lost Worlds | `forgottn`, `forgottna`, `forgottnj`, `forgottnu`, `forgottnua`, `forgottnuaa`, `forgottnuc`, `forgottnue`, `lostwrld`, `lostwrldo` |
| Ghouls’n Ghosts / Daimakaimura | `ghouls`, `ghoulsu`, `daimakai`, `daimakair` |
| Gulun.Pa! | `gulunpa` |
| The King of Dragons | `kod`, `kodj`, `kodja`, `kodr1`, `kodr2`, `kodu` |
| Knights of the Round | `knights`, `knightsj`, `knightsja`, `knightsu` |
| Magic Sword: Heroic Fantasy | `msword`, `mswordj`, `mswordr1`, `mswordu` |
| Mega Man: The Power Battle | `megaman`, `megamana`, `rockmanj` |
| Mega Twins | `mtwins`, `chikij` |
| Mercs | `mercs`, `mercsj`, `mercsu`, `mercsur1` |
| Muscle Bomber Duo | `mbombrd`, `mbombrdj` |
| Nemo | `nemo`, `nemoj`, `nemoja`, `nemor1` |
| Pang! 3 | `pang3`, `pang3b`, `pang3j`, `pang3r1` |
| Pnickies | `pnickj` |
| Quiz & Dragons | `qad`, `qadjr` |
| Quiz Tonosama no Yabou 2 Zenkoku-ban | `qtono2j` |
| Saturday Night Slam Masters / Muscle Bomber | `slammast`, `slammastu`, `mbomberj` |
| Street Fighter II: The World Warrior | `sf2`, `sf2ea`, `sf2eb`, `sf2ed`, `sf2em`, `sf2en`, `sf2j`, `sf2j17`, `sf2ja`, `sf2jc`, `sf2jf`, `sf2jh`, `sf2jl`, `sf2qp1`, `sf2qp2`, `sf2ua`, `sf2ub`, `sf2uc`, `sf2ud`, `sf2uf`, `sf2ug`, `sf2uh`, `sf2ui`, `sf2uk` |
| Street Fighter II′: Champion Edition | `sf2ce`, `sf2acc`, `sf2acca`, `sf2accp2`, `sf2cebltw`, `sf2ceea`, `sf2ceec`, `sf2ceja`, `sf2cejb`, `sf2cejc`, `sf2cet`, `sf2ceua`, `sf2ceub`, `sf2ceuc`, `sf2ceupl`, `sf2rb3`, `sf2red`, `sf2redp2`, `sf2v004`, `sf2yyc` |
| Street Fighter II′: Champion Re-Edit v0.29.7 | `sf2cre` |
| Street Fighter II′: Hyper Fighting | `sf2hf`, `sf2hfj`, `sf2hfu`, `sf2hfsce` |
| Street Fighter Zero / Alpha | `sfzch`, `sfach`, `sfzbch` |
| Strider | `strider`, `striderj`, `striderjr`, `striderua`, `strideruc` |
| The Punisher | `punisher`, `punisherh`, `punisherj`, `punisheru` |
| Three Wonders / Wonder 3 | `3wonders`, `3wondersbi`, `3wondersh`, `3wondersr1`, `wonder3` |
| U.N. Squadron | `unsquad`, `area88`, `area88r` |
| Varth: Operation Thunderstorm | `varth`, `varthj`, `varthjr`, `varthr1`, `varthu` |
| Warriors of Fate | `wof`, `wofa`, `wofch`, `wofj`, `wofr1`, `wofu` |
| Willow | `willow`, `willowj`, `willowu`, `willowuo` |

Open the MiSTer OSD after name entry to write the NVRAM to disk. In Ghouls’n
Ghosts and Mega Twins, wait for the results screen to close first. The core
loads the variant's own `.nvm` file on the next launch.

Like CPS2, the variants use revision-specific M68000 ROM hooks and a 4 KiB
score PROM at `$500000–$500FFF`. The save hooks run after the native name
editor finalizes the retained entries. Restore runs after the game's own
ranking initializer. Mega Twins saves 100 scores and the labels for its top
ten when the results screen closes. Cadillacs and Dinosaurs, Captain Commando,
Knights of the Round, and The Punisher save 50 rows each. Magic Sword, Mercs,
Strider, Varth, and Willow save ten rows each. 1941, Capcom World 2, Carrier
Air Wing, Dynasty Wars, Ghouls’n Ghosts, The King of Dragons, Nemo, U.N.
Squadron, and Warriors of Fate save five rows each. Mega Man and Quiz
Tonosama save the five rows in each of their score and time rankings.
Pnickies saves five stage rankings and five score rankings. Final Fight
saves its three displayed rows. Pang! 3, Gulun.Pa!, Street Fighter Zero /
Alpha, Slam Masters, and Muscle Bomber Duo retain both native tables. Three
Wonders saves the rankings and running best for all three modes. Forgotten
Worlds and both Quiz & Dragons revisions save five rows each. Street
Fighter II retains the native score rankings and their running best.

The running best is also included for 1941,
Captain Commando, Carrier Air Wing, Dynasty Wars, Final Fight, Ghouls’n
Ghosts, Forgotten Worlds, Gulun.Pa!, Knights of the Round, Magic Sword,
Mega Twins, Mercs, Nemo, Pnickies, Strider, The Punisher, U.N. Squadron,
Varth, Warriors of Fate, and Willow.

Magical Pumpkin and Pokonyan! Balloon are interactive rides without a
score table. Their standard MRAs support the four save-state slots.

The score code uses a separate 93C86 serial port at `$501001`. The first 128
bytes of the 2 KiB NVRAM image are reserved for the original settings device.
To import Warriors of Fate settings, copy the original 128-byte `.nvm` to
the corresponding variant's filename. Rankings use a versioned record with
a CRC and a commit marker. A blank or invalid record leaves the game's
default rankings.

Loading a save state leaves the score EEPROM intact. On the next score
save, the game merges the retained results with any eligible rankings
recorded after that snapshot. A snapshot requested during a score transaction
waits for the transaction to finish.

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
