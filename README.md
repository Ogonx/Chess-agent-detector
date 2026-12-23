# Chess Agent Detector

AI agents can now control a mouse and play online chess for someone. This project tests whether they can be caught by how the mouse moves.

**Work in progress.** There is no detector yet. So far there is a mouse logger, a simple test bot, and a first comparison between the two.

## First results

A green square lights up on an 8x8 board and has to be clicked, 20 times per run. The first click of each run is left out.

| | Human (95 clicks) | Jump bot (19 clicks) |
|---|---|---|
| Mouse points recorded per click (median) | 243 | 1 |
| Fewest and most points | 64 to 491 | 1 to 1 |
| Distance from the square's centre (median) | 15.3 px | 1.4 px |
| Closest and furthest from the centre | 1.0 to 37.5 px | 1.4 to 1.4 px |
| Path straightness (median, 1 is a straight line) | 0.84 | no movement |

The bot lands on the same spot in every square and leaves no path.

## Limits

- All the human data comes from one person, me.
- The bot is a stand-in I wrote. It has not been compared with a real AI agent yet.
- This bot is easy to catch. Harder ones come next.
- Mouse data cannot catch someone who is told the move and plays it by hand.

## What is in here

- `index.html`: the board and mouse logger. Open it in a browser.
- `ChessBot/`: the test bot, written in C++ with the Windows API. It only looks for the green square on the logger page and does not play chess.
- `human-*.json` and `agent-*.json`: the recorded runs.

## Running it

1. Open `index.html` and choose human or agent.
2. For a human run, press Start and click the green squares.
3. For a bot run, build `ChessBot/ChessBot.sln` in Visual Studio on Windows, run it, then press Start on the page and let go of the mouse.
4. Press Save data.

## Next

- [ ] A bot that glides in a straight line
- [ ] A bot that wanders like a person, then snaps to the target
- [ ] A real chess board that records both clicks of each move
- [ ] Runs from a real AI agent
- [ ] A detector, with its false positive rate measured
