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
4. When you like it, drag a tile (Chords, Bass, Melody, Full loop, Song...) from the
   plugin onto a track in Reason's sequencer. Put the MIDI on your own Reason
   instruments and mute the plugin (or keep its sounds as a sketch).
   If dragging doesn't work, click the tile instead: it saves the .mid file to
   Music > OutCold Chord Generator and opens the folder, so you can drag it from
   Finder or use File > Import MIDI File.

WHAT'S ON SCREEN
  Top left    Verse / Hook / Bridge: each section keeps its own chords and melody.
              Loop section / Playing song: loop the section you're on, or play the
              arrangement (pick it from the Song menu, e.g. V-H-V-H-B-H).
              Edit melody: click an empty spot to add a note (drag right to make it
              longer), drag a note to move it, click a note to delete it.
  Piano roll  ice blue = chords, orange = melody, cream = countermelody, grey = bass
  Buttons     Play (preview), New chords, New melody, Undo
  Chord cards click to hear and select a bar, Lock keeps it, Swap replaces it.
              "borrowed" marks a surprise chord from the parallel key.
  Tiles       drag into Reason, or click to save into Music > OutCold Chord Generator:
              MIDI: Chords, Bass, Melody, Counter (this section), Full loop (this
              section, chords first), Song (whole arrangement)
              Audio: Full mix (everything you hear, as WAV) and Top line (just the
              melody as WAV, starting on bar 1 of the section, or the whole song
              in Song mode; levelled to about -1 dB)

TABS ON THE RIGHT
  Style   OutCold Starter Pack (6 ready-made presets), style, key, 4 or 8 bars,
          triads / 7ths / lush chords, Mood (dark to bright: shapes the next chords),
          Borrowed chords, Voicing (smooth, root, 1st or 2nd inversion) and Spread
          (close, open, wide), Tempo
  Sound   chord sound (keys, warm pad, pluck, bell, organ), chord pattern (block or
          arpeggio up / down / up-down / random, 8ths or 16ths), Strum (0-80 ms
          between chord notes, Down / Up / Alternate, also in the MIDI), melody sound and
          countermelody sound (bell, keys, pluck, flute, saw lead), drums on/off,
          Groove (3 per style, with hi-hat rolls and triplets), 808 slides,
          Humanize (loosens timing and velocity, also in the exported MIDI)
  Melody  melody on/off, comes in after the first loop or straight away,
          Phrase or Hook (a 2-bar motif that repeats with a new ending every other
          time), density, countermelody on/off
  Tools   Chord detector: click keys or play your MIDI keyboard, it names the chord,
          puts it in the selected bar, and suggests what could come next
  Save    Save idea / Load / Delete (ideas are shared by every project),
          Export preset / Import preset (.ocpreset files you can share)

  Volume is top right. Notes from a MIDI keyboard play the chord sound.
  Everything is saved with your Reason song.

HOW THE MELODY IS WRITTEN
  Notes on strong beats are chord tones, passing notes come from the style's scale
  (skipping notes that clash with the chord), bar 3 repeats bar 1's rhythm and
  shape so it sounds like a hook, and every 4th bar resolves. The countermelody
  follows the 3rds and 7ths of each chord and moves when the melody rests.

FILES
  Music/OutCold Chord Generator/          saved MIDI and WAV files
  Music/OutCold Chord Generator/Ideas/    saved ideas
  Music/OutCold Chord Generator/Presets/  exported presets

LINK
----
LINK (on by default) shares the song's key between OutCold Chord Generator 1.4, OutCold 808 Knock and
Outcold Hi-Hat Machine 2.0. Change the key in one and the others follow. When a song loads, the Chord
Generator leads. 808 Knock's 808 follows the Chord Generator's chords, and dips when the Hi-Hat
Machine's kick hits. Turn LINK off if you have two songs open at once.
