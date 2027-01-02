# Where the sounds come from

Nothing here is a recording: every sound and tune is made by these scripts (python3 with numpy and scipy, plus a C compiler).

- `gen_engine.py`  the engines, cars and bikes, five speeds each, on and off the gas
- `gen_extra.py`   the lock-picking bits
- `gen_reload.py`   magazines, slides, shells and the pump
- `sfx/`           guns, fists, crashes, doors, footsteps, the interface
- `city/`          ambience, weather, animals, sirens, tyres
- `music/`         the twelve radio tunes and their adverts
- `music/st6.py` a third tune for every station, as unlike the others as it'll go, and `music/idents.py` what each station plays between tunes
- `addradio.py`   puts those two into `assets/radio.bin` next to what's already there
- `radio_stations.py`, `music/st7.py`, `music/voice.*`  the last two stations, RENT CONTROL and SLOW LANE, and the robot who sings. `addradio.py --stations` adds stations to the end
- `pack.py`        puts the finished WAVs into `assets/snd.bin` and streams the music into `assets/radio.bin`

`pack.py <work> assets` expects `<work>/{sfx,city,engine,extra,music}/out/` with each folder's WAVs and `manifest.json`.
The generators in `sfx/`, `city/` and `music/` were written to run from `<work>/<name>/gen/`.
