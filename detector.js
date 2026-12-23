const ChessAgentDetector = (() => {
  const SQUARE_SIZE = 70;
  const MIN_CLICKS = 10;
  const MIN_TIMED_MOVES = 15;
  const SNAP_PIXELS = 40;
  const LANDING_ZONE = 10;
  const SNAP_SHARE = 0.25;
  const GHOST_SHARE = 0.25;
  const TELEPORT_PATH_SHARE = 0.5;
  const TELEPORT_SHARE = 0.25;
  const FAST_HAND_MS = 80;
  const FAST_HAND_SHARE = 0.25;
  const MIN_SPREAD = 3;
  const STRAIGHT_LIMIT = 0.985;
  const STRAIGHT_SHARE = 0.5;
  const STEADY_RATIO = 2.5;
  const AWAY_MIN_MS = 500;
  const AWAY_THEN_MOVE_MS = 10000;
  const AWAY_SHARE = 0.3;

  function distance(a, b) {
    return Math.hypot(a.x - b.x, a.y - b.y);
  }

  function average(values) {
    return values.reduce((total, value) => total + value, 0) / values.length;
  }

  function percentile(values, share) {
    const sorted = [...values].sort((a, b) => a - b);
    const position = (sorted.length - 1) * share;
    const low = Math.floor(position);
    const high = Math.ceil(position);
    return sorted[low] + (sorted[high] - sorted[low]) * (position - low);
  }

  function readSquareTest(session) {
    const clicks = session.rounds.slice(1).map((round, i) => ({
      start: session.rounds[i].click,
      points: round.points,
      click: round.click,
      touch: false
    }));
    return { clicks, times: [], hands: [], aways: [] };
  }

  function readChess(session) {
    const clicks = [];
    session.moves.forEach(move => {
      const points = move.points.map(([x, y, t]) => ({ x, y, t }));
      const touch = move.pointer !== "mouse";
      clicks.push({ start: move.start, points: points.filter(p => p.t <= move.pick.t), click: move.pick, touch });
      clicks.push({ start: move.pick, points: points.filter(p => p.t > move.pick.t && p.t <= move.place.t), click: move.place, touch });
    });
    return {
      clicks: clicks.slice(1),
      times: session.moves.slice(1).map(move => move.place.t),
      hands: session.moves.slice(1).filter(move => move.pointer === "mouse").map(move => move.place.t - move.pick.t),
      aways: session.moves.slice(1).filter(move => move.away).map(leftThenMoved)
    };
  }

  function leftThenMoved(move) {
    return move.away.some(visit => visit.back !== null
      && visit.back - visit.left >= AWAY_MIN_MS
      && move.place.t - visit.back <= AWAY_THEN_MOVE_MS);
  }

  function isSnap(item) {
    if (item.points.length === 0) return false;
    const path = item.start ? [item.start, ...item.points, item.click] : [...item.points, item.click];
    let i = path.length - 1;
    while (i > 0 && distance(path[i - 1], item.click) <= LANDING_ZONE) i--;
    return i > 0 && distance(path[i - 1], path[i]) > SNAP_PIXELS;
  }

  function isTeleport(item) {
    if (item.points.length === 0) return false;
    const path = item.start ? [item.start, ...item.points, item.click] : [...item.points, item.click];
    let travelled = 0;
    let biggest = 0;
    for (let i = 1; i < path.length; i++) {
      const step = distance(path[i], path[i - 1]);
      travelled += step;
      biggest = Math.max(biggest, step);
    }
    return biggest > SNAP_PIXELS && biggest / travelled > TELEPORT_PATH_SHARE;
  }

  function isStraight(item) {
    if (item.points.length < 5) return false;
    const path = [...item.points, item.click];
    let travelled = 0;
    for (let i = 1; i < path.length; i++) travelled += distance(path[i], path[i - 1]);
    return travelled > 0 && distance(path[0], item.click) / travelled >= STRAIGHT_LIMIT;
  }

  function isGhost(item) {
    return item.points.length === 0 && (!item.start || distance(item.start, item.click) > LANDING_ZONE);
  }

  function landingSpread(clicks) {
    const spots = clicks.map(item => ({ x: item.click.x % SQUARE_SIZE, y: item.click.y % SQUARE_SIZE }));
    const centre = { x: average(spots.map(s => s.x)), y: average(spots.map(s => s.y)) };
    return percentile(spots.map(s => distance(s, centre)), 0.5);
  }

  function analyse(session) {
    const data = session.type === "chess" ? readChess(session) : readSquareTest(session);
    const mouse = data.clicks.filter(item => !item.touch);
    if (mouse.length < MIN_CLICKS) return null;

    const snaps = mouse.filter(isSnap).length;
    const teleports = mouse.filter(isTeleport).length;
    const fastHands = data.hands.filter(time => time < FAST_HAND_MS).length;
    const ghosts = mouse.filter(isGhost).length;
    const straight = mouse.filter(isStraight).length;
    const aways = data.aways.filter(Boolean).length;
    const spread = landingSpread(mouse);
    const ratio = data.times.length >= MIN_TIMED_MOVES ? percentile(data.times, 0.9) / percentile(data.times, 0.1) : null;

    const flags = {
      snap: snaps / mouse.length >= SNAP_SHARE,
      teleport: teleports / mouse.length >= TELEPORT_SHARE,
      hands: data.hands.length >= MIN_CLICKS && fastHands / data.hands.length >= FAST_HAND_SHARE,
      ghost: ghosts / mouse.length >= GHOST_SHARE,
      spread: spread < MIN_SPREAD,
      straight: straight / mouse.length >= STRAIGHT_SHARE,
      away: data.aways.length >= MIN_TIMED_MOVES && aways / data.aways.length >= AWAY_SHARE,
      steady: ratio !== null && ratio < STEADY_RATIO
    };
    return { total: mouse.length, snaps, teleports, fastHands, handTotal: data.hands.length, aways, awayTotal: data.aways.length, ghosts, straight, spread, ratio, flags, count: Object.values(flags).filter(Boolean).length };
  }

  function biggestJump(item) {
    const path = item.start ? [item.start, ...item.points, item.click] : [...item.points, item.click];
    let biggest = 0;
    for (let i = 1; i < path.length; i++) biggest = Math.max(biggest, distance(path[i], path[i - 1]));
    return biggest;
  }

  function explainMoves(session) {
    return session.moves.map((move, i) => {
      const reasons = [];
      const [pick, place] = readChess({ moves: [move, move] }).clicks.slice(1);
      const parts = i === 0 ? [["put down", place]] : [["pick up", pick], ["put down", place]];
      if (move.pointer === "mouse") {
        parts.forEach(([name, item]) => {
          if (isGhost(item)) reasons.push(`No mouse movement before the ${name} click`);
          else if (isSnap(item)) reasons.push(`Mouse jumped ${Math.round(biggestJump(item))} px onto the ${name} spot`);
          else if (isTeleport(item)) reasons.push(`Mouse jumped ${Math.round(biggestJump(item))} px on the way to the ${name} spot`);
        });
        const hand = move.place.t - move.pick.t;
        if (i > 0 && hand < FAST_HAND_MS) reasons.push(`Put down ${Math.round(hand)} ms after picking up`);
      }
      if (i > 0 && move.away && leftThenMoved(move)) reasons.push("Left the page, came back and moved");
      return reasons;
    });
  }

  return { analyse, explainMoves, distance, average, percentile, MIN_CLICKS, MIN_TIMED_MOVES };
})();
