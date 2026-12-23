# Chess Agent Detector

AI agents can now control a mouse and play online chess for someone. This project tests whether they can be caught by how the mouse moves.

**Work in progress.** So far there is a mouse logger, a test bot with three movement styles, and a first rule-based detector. There is no real chess board yet.

## How it works

A green square lights up on an 8x8 board and has to be clicked, 20 times per run. The logger saves the mouse path and every click. The detector then checks each run for four things:

| Rule | What it looks for |
|---|---|
| Snap | One step of more than 40 px in at least 25% of moves |
| Ghost click | A click with no mouse movement before it in at least 25% of moves |
| Landing spread | Clicks landing on almost the same spot in every square (under 3 px) |
| Straight moves | At least half of the moves are almost perfectly straight |

One flag means worth a look. Two or more means suspicious. A person should always make the final call.

## Results so far

The first click of each run is left out.

| Run | Snaps | Landing spread | Straight moves | Verdict |
|---|---|---|---|---|
| Human, 5 runs | 0 / 95 | 11.2 to 20.7 px | 0 / 95 | Looks human |
| Jump bot | 19 / 19 | 0.0 px | 0 / 19 | Suspicious |
| Glide bot | 0 / 19 | 0.0 px | 19 / 19 | Suspicious |
| Wander then snap bot | 19 / 19 | 0.0 px | 0 / 19 | Suspicious |

No run has triggered the ghost click rule yet.

## Limits

- The rules were chosen after looking at these same runs, so this is not a fair test yet. It needs new data.
- All the human data comes from one person, me, so the false positive rate is unknown.
- The bots are stand-ins I wrote. They have not been compared with a real AI agent yet.
- Mice that report less often leave bigger gaps between points, so the 40 px limit may need to change.
- Mouse data cannot catch someone who is told the move and plays it by hand.

## What is in here

- `index.html`: the board and mouse logger
- `detector.html`: the detector
- `ChessBot/`: the test bot, written in C++ with the Windows API. It only looks for the green square on the logger page and does not play chess.
- `Human Data/` and `Agent Data/`: the recorded runs

## Running it

1. Open `index.html` in a browser and choose human or agent.
2. For a human run, press Start and click the green squares.
3. For a bot run, build `ChessBot/ChessBot.sln` in Visual Studio on Windows, run it, pick a mode, then press Start on the page and let go of the mouse.
4. Press Save data.
5. Open `detector.html` and choose the saved files.

## Next

- [ ] A real chess board that records both clicks of each move
- [ ] Move timing rules
- [ ] Human data from other people and other mice
- [ ] Runs from a real AI agent
- [ ] False positive rate measured on people the detector has not seen
