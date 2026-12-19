OUTCOLD CHORD GENERATOR - chords and a top line for your beats (VST3 for Reason, AU, Mac)
=======================================================================================

Pick a style, generate a chord progression, and let a melody come in on top once
the chords are established. Hear it in time with your song, then drag the MIDI
straight into Reason's sequencer.

STYLES
  Trap      dark minor chords, 808 bass, bell lead (140 BPM)
  Drill     sliding, ominous minor (142 BPM)
  Hip hop   boom bap, jazzy 7ths, swing (90 BPM)
  R&B       smooth 9th/11th/13th chords (76 BPM)
  Lo-fi     dusty, mellow, heavy swing (80 BPM)
  Gospel    church chords with passing diminished chords (72 BPM)

INSTALL (easiest)
1. On GitHub, open this repo's Releases page and download
   "OutCold Chord Generator Installer.pkg" from "Latest build".
   (Or: Actions tab > newest green run > Artifacts.)
2. Double-click the .pkg.
   macOS may say it can't check the developer. Open System Settings >
   Privacy & Security, scroll down and click "Open Anyway", then run it again.
3. It installs the VST3 (for Reason) and the AU (for Logic / GarageBand).

BUILD IT YOURSELF (instead of the installer)
1. Download this repo (Code > Download ZIP) and unzip it.
2. Double-click "Install OutCold Chord Generator.command"
   (or open Terminal, type  bash  with a space, drag build.sh in, press Enter).
3. Wait a few minutes. If it asks to install Apple's developer tools, say yes,
   then run it again.

USE IT IN REASON
1. Restart Reason (or rescan plugins in Preferences > Plugins).
2. Create a new instrument: Browser > Plugins > OutCold > OutCold Chord Generator.
3. Press play in Reason. The plugin follows Reason's tempo and plays its chords,
   bass, drums and melody in time. Or press Play inside the plugin to preview
   without starting Reason's transport.
4. When you like it, drag a tile (Chords, Bass, Melody or Full loop) from the
   plugin onto a track in Reason's sequencer. Put the MIDI on your own Reason
   instruments and mute the plugin (or keep its sounds as a sketch).
   If dragging doesn't work, click the tile instead: it saves the .mid file to
   Music > OutCold Chord Generator and opens the folder, so you can drag it from
   Finder or use File > Import MIDI File.

CONTROLS
  New chords      new progression for the style (locked chords stay)
  New melody      new top line over the same chords
  Undo            step back
  Chord cards     click a card to hear the chord, Lock to keep it, Swap to replace it
  Key / Length    any key, 4 or 8 bars
  Chord colour    triads, 7ths, or lush 9/11/13 chords
  Tempo           preview tempo and the tempo saved in the MIDI files
  Drums and bass  turns the groove on or off
  Melody on       turns the top line on or off
  Comes in        after the first loop of chords, or straight away
  Density         sparse, normal or busy melody
  Volume          top right

  You can also play the plugin from a MIDI keyboard: notes play the chord sound.

HOW THE MELODY IS WRITTEN
  Notes on strong beats are chord tones, passing notes come from the style's scale
  (skipping notes that clash with the chord), bar 3 repeats bar 1's rhythm and
  shape so it sounds like a hook, and every 4th bar resolves.
