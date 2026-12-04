Sound files live in resources/audio and are copied to shadow_assets next to
the exe when the game builds. Missing files are skipped, so the game still
runs without them.

Sound effects (.wav, mono 44.1kHz):
    footstep.wav      walking stride
    sprint.wav        sprinting stride
    crouch.wav        crouching stride
    throw.wav         noise emitter thrown
    distraction.wav   emitter landing
    pickup.wav        keycard or drive collected
    locked.wav        locked door with no keycard
    menu_move.wav     menu selection moved
    menu_select.wav   menu item confirmed

Music (.ogg, looped):
    infiltration.ogg  normal play
    alarm.ogg         guards alerted

The stride sounds are trimmed to 0.22s because they play on every step, up to
about seven times a second while sprinting.

SFML cannot play mp3. Convert anything downloaded as mp3, for example:
    ffmpeg -i in.mp3 -ac 1 -ar 44100 -c:a pcm_s16le out.wav
    oggenc -q 4 -o out.ogg in.wav

All current sounds came from Pixabay.
