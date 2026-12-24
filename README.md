# Chess Agent Detector

AI agents can now take over the mouse and play online chess for someone. This tool spots them by how the mouse moves, and shows the reason for every flag.

**[Try it in your browser](https://ogonx.github.io/Chess-agent-detector/)** or **[see it catch an AI](https://ogonx.github.io/Chess-agent-detector/player.html?example=agent)**

| Human | AI agent |
|---|---|
| ![A curved mouse path between two squares](images/human.png) | ![Dashed red lines where the mouse jumped between squares](images/agent.png) |

**Version 1.** You can record a game, check it against eight rules, combine several games from one player and replay the mouse path of any move. It has only been tested on my own games, a test bot I wrote and one AI agent, so do not use it to ban anyone. See [Limits](#limits).

## How it works

The pages save the mouse path and every click. On the chess board, each move has two clicks: picking the piece up and putting it down. The detector then checks each file for eight things:

| Rule | What it looks for |
|---|---|
| Snap | A step of more than 40 px that lands on the spot that gets clicked, in at least 25% of clicks |
| Teleport | One step of more than 40 px that makes up over half of the whole path, in at least 25% of clicks |
| Fast hands | Chess only. Less than 80 ms between picking a piece up and putting it down, in at least 25% of moves |
| Ghost click | A click with no mouse movement before it, in at least 25% of clicks |
| Landing spread | Clicks landing on almost the same spot in every square (under 3 px) |
| Straight paths | At least half of the paths are almost perfectly straight |
| Slow / fast moves | Chess only. Slow moves take less than 2.5 times as long as fast ones (90th and 10th percentile) |
| Left, then moved | Chess only. The player left the page for at least half a second during their turn and moved within 10 seconds of coming back, in at least 30% of moves |

One flag means worth a look. Two or more means suspicious. A person should always make the final call.

## Results

The first click of each file is left out. Verdicts are from the current rules.

| File | Snaps | Teleports | Ghost clicks | Fast hands | Landing spread | Slow / fast | Flags |
|---|---|---|---|---|---|---|---|
| Human, square test, 7 runs | 0 / 133 | 0 / 133 | 0 / 133 | not tested | 6.2 to 20.7 px | not tested | 0 |
| Human, chess, normal speed | 1 / 147 | 1 / 147 | 0 / 147 | 0 / 73 | 9.9 px | 25.5x | 0 |
| Human, chess, as fast as possible | 0 / 53 | 0 / 53 | 0 / 53 | 0 / 26 | 11.0 px | 7.2x | 0 |
| Human, chess, dragging the pieces | 0 / 85 | 0 / 85 | 0 / 85 | 0 / 42 | 11.6 px | 8.2x | 0 |
| Test bot, wander then snap, chess | 39 / 39 | 2 / 39 | 0 / 39 | 0 / 19 | 0.0 px | 1.4x | 3 |
| Claude with Stockfish, chess | 0 / 39 | 0 / 39 | 37 / 39 | 19 / 19 | 0.0 px | 1.2x | 4 |
| Claude with Stockfish, trying to hide | 0 / 35 | 33 / 35 | 0 / 35 | 15 / 17 | 16.9 px | 3.5x | 2 |

The three square test bots (jump, glide, wander then snap) are also all flagged.

## A real AI agent beat the first version

Claude, an AI agent that can control a browser, played two games on the chess page with Stockfish choosing the moves.

- **Game 1:** it clicked normally. The rules were already fixed, and it was caught with 3 flags.
- **Game 2:** it hovered near each square first, clicked a slightly different spot each time and mixed up its timing. It got through with **0 flags**.

The teleport and fast hands rules were added after that. They catch game 2, but they were built from it, so they still need a fair test on new games.

## Player report

One game can be luck, so `player.html` looks at several games from the same player. It lists the reasons for each game, then uses Stockfish to show three things about the moves:

- how many **hard moves** they found, where one move was clearly better than the rest and was not an obvious capture or a reply to check
- how often they matched the engine's best move
- how much they lost per move on average

Any game can be opened for a closer look. It shows the board, the recorded mouse path, the time taken and the reasons for each move, next to what is usual for that player. If a game has any reasons, the one with the most opens first.

The move quality numbers never change the result. There is no data yet on what is normal at each rating, and strong players would score high.

## A near false flag

The first snap rule counted any step over 40 px. In my first chess game, 18 of 73 moves had one, just under the 25% limit, even though I was playing by hand. 16 came from a bug where the page froze while the computer was thinking and lost track of the cursor. The others came from the mouse leaving the window and coming back. The bug is fixed, and the rule now only counts a big step if it lands on the spot that gets clicked.

## Limits

- Most rules were chosen or changed after looking at these same files, so this is not a fair test yet. It needs new data.
- All the human data comes from one person, me, so the false positive rate is unknown.
- Only one real AI agent has been tested, and it clicks through its own browser. Other agents may behave differently.
- An agent that draws a full, human-looking mouse path at a human speed would probably still get through.
- The timing limit was set after one human game. It has held up on my later games, but other people may need a different limit.
- Mice that report less often leave bigger gaps between points, so the 40 px limit may need to change.
- Leaving the page is weak evidence on its own. People change music or answer messages. It also misses anyone using a phone or a second screen without clicking on it. This rule has not been tested on a real cheater yet.
- Mouse data cannot catch someone who is told the move and plays it by hand.

## What is in here

- `index.html`: the home page
- `click-test.html`: the square clicking test
- `chess.html`: the chess board and move logger, with a simple computer opponent
- `chess-lib.js`: the chess rules, from [chess.js](https://github.com/jhlywa/chess.js)
- `detector.html`: checks saved files one by one
- `player.html`: puts all of one player's chess games into one report, with a Stockfish check of the moves
- `detector.js`: the rules, shared by both pages
- `engine/`: Stockfish for the browser, under its own GPL licence
- `ChessBot/`: the test bot, written in C++ with the Windows API. It only clicks green squares. In test bot mode, the chess page chooses the moves and lights them up.
- `Human Data/`, `Agent Data/` and `Test Data/`: the recorded runs. `Test Data` holds games where I switched tabs on purpose.

## Running it

1. Open `click-test.html` or `chess.html` in a browser and choose who is playing.
2. For a human run, press Start or New game and play.
3. For a bot run, build `ChessBot/ChessBot.sln` in Visual Studio on Windows, run it, pick a mode, then press Start or New game on the page and let go of the mouse.
4. Press Save data.
5. Open `detector.html` and choose the saved files.
6. For the player report, use the [live page](https://ogonx.github.io/Chess-agent-detector/player.html). The Stockfish part does not work when the file is opened from a folder.

## What would make it better

- Games from other people and other mice, to measure how often honest players get flagged
- Games from other AI agents
- A recorder that other chess sites can add to their own board
- A server that runs the game, so a player cannot edit their own data
- Finding out what is normal for move quality at each rating
