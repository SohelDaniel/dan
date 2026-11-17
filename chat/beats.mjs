// A scene, line by line as Claude writes it, becomes beats for the stage.
//
// A beat is a sentence and the lines after it, sent when the next sentence is written. A sentence is announced the
// moment it is written, so its audio is on the way before its beat. The picture that opens a scene (the lines before
// its first sentence) goes with that sentence: the stage shows nothing ahead of the voice, and the engine, knowing
// the sentence, can bring each thing in on the word that names it.
//
//   announce(sayLine)   a sentence has been written
//   send(lines)         a beat is complete
export function beats({ announce, send }) {
  let beat = [], spoken = false;
  return {
    line(l) {
      if (l.trim().startsWith('Say:')) {
        announce(l.trim());
        if (spoken) { send(beat); beat = []; } // the previous beat is complete
        spoken = true;
      }
      beat.push(l);
    },
    end() { // the scene is over: what is left goes, and the next scene opens the same way
      send(beat);
      beat = [];
      spoken = false;
    },
  };
}
