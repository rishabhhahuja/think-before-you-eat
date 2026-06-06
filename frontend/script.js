/* Think Before You Eat - frontend
 *
 * Connects to the C++ backend via the JSON HTTP API exposed by main.cpp.
 * The frontend ticks the game by POSTing /api/game-state with the latest
 * desired direction every TICK_MS and rendering the response.
 */

const API = (path) => path; // same origin

const TICK_MS = 140;             // game tick rate
const RENDER_INTERPOLATION = true; // smooth movement between ticks

const GHOST_COLORS = {
  BFS: '#ff6b6b',
  DFS: '#ffb86b',
  Dijkstra: '#6bd1ff',
  Greedy: '#b56bff'
};

const dirVectors = {
  UP: [-1, 0],
  DOWN: [1, 0],
  LEFT: [0, -1],
  RIGHT: [0, 1]
};

const state = {
  data: null,                 // last server state
  prevPositions: new Map(),   // entityId -> {r,c} from last tick (for interp)
  newPositions: new Map(),    // entityId -> {r,c} for current tick
  lastTickTime: 0,
  desiredDir: 'NONE',
  paused: false,
  cell: 30,                   // pixels per cell (recomputed)
  showPaths: true,
  showVisited: false,
  mouthPhase: 0
};

const canvas = document.getElementById('board');
const ctx = canvas.getContext('2d');

const ui = {
  score:   document.getElementById('score'),
  lives:   document.getElementById('lives'),
  pellets: document.getElementById('pellets'),
  tick:    document.getElementById('tick'),
  algo:    document.getElementById('algo'),
  puSpeed:  document.getElementById('puSpeed'),
  puFreeze: document.getElementById('puFreeze'),
  puMulti:  document.getElementById('puMulti'),
  puGod:    document.getElementById('puGod'),
  puFright: document.getElementById('puFright'),
  ghostList: document.getElementById('ghostList'),
  cheatInput: document.getElementById('cheatInput'),
  cheatStatus: document.getElementById('cheatStatus'),
  leaderboard: document.getElementById('leaderboard'),
  playerName: document.getElementById('playerName'),
  overlay: document.getElementById('overlay'),
  overlayTitle: document.getElementById('overlayTitle'),
  overlayBody: document.getElementById('overlayBody'),
  showPaths: document.getElementById('showPaths'),
  showVisited: document.getElementById('showVisited'),
};

// ----- Networking ----------------------------------------------------------
async function getJSON(url) {
  const r = await fetch(url);
  return await r.json();
}
async function postJSON(url, body) {
  const r = await fetch(url, {
    method: 'POST',
    headers: {'Content-Type': 'application/json'},
    body: JSON.stringify(body || {})
  });
  return await r.json();
}

// ----- Game loop -----------------------------------------------------------
async function tick() {
  if (state.paused) {
    state.lastTickTime = performance.now();
    return;
  }
  try {
    const json = await postJSON('/api/game-state', {
      direction: state.desiredDir,
      tick: true
    });
    onState(json);
  } catch (e) {
    console.error('tick error', e);
  }
}

function onState(data) {
  // Save previous positions for interpolation
  state.prevPositions = state.newPositions;
  state.newPositions = new Map();
  if (data.player) state.newPositions.set('player', { r: data.player.r, c: data.player.c });
  for (const g of (data.ghosts || [])) {
    state.newPositions.set('ghost-' + g.id, { r: g.r, c: g.c });
  }
  state.data = data;
  state.lastTickTime = performance.now();
  updateUI(data);
  if (data.gameOver) showGameOver(data);
}

function updateUI(d) {
  ui.score.textContent = d.score;
  ui.lives.textContent = d.lives;
  ui.pellets.textContent = `${d.pelletsEaten} / ${d.totalPellets}`;
  ui.tick.textContent = d.tick;
  ui.algo.textContent = d.currentAlgorithm || '-';
  ui.puSpeed.textContent  = d.powerups.speed;
  ui.puFreeze.textContent = d.powerups.freeze;
  ui.puMulti.textContent  = d.powerups.multiplier;
  ui.puGod.textContent    = d.powerups.godmode;
  ui.puFright.textContent = d.powerups.frightened;

  // Ghost list
  ui.ghostList.innerHTML = '';
  for (const g of (d.ghosts || [])) {
    const li = document.createElement('li');
    const dot = document.createElement('span');
    dot.className = 'ghost-dot';
    dot.style.background = GHOST_COLORS[g.kind] || '#fff';
    li.appendChild(dot);
    const name = document.createElement('span');
    name.textContent = `${g.kind}${g.frightened ? ' (frightened)' : ''}`;
    li.appendChild(name);
    const meta = document.createElement('span');
    meta.style.color = 'var(--muted)';
    meta.textContent = `(${g.r},${g.c})`;
    li.appendChild(meta);
    ui.ghostList.appendChild(li);
  }
}

function showGameOver(d) {
  ui.overlayTitle.textContent = d.win ? 'You won!' : 'Game over';
  ui.overlayBody.textContent = `Final score: ${d.score}, pellets: ${d.pelletsEaten}/${d.totalPellets}`;
  ui.overlay.classList.remove('hidden');
}
function hideGameOver() { ui.overlay.classList.add('hidden'); }

// ----- Rendering -----------------------------------------------------------
function resizeBoard(rows, cols) {
  // Fit canvas to a reasonable size; 30px cells default
  const cell = Math.floor(Math.min(630 / cols, 630 / rows));
  state.cell = Math.max(16, cell);
  canvas.width = cols * state.cell;
  canvas.height = rows * state.cell;
}

function lerp(a, b, t) { return a + (b - a) * t; }

function getDrawPosition(id, current) {
  const prev = state.prevPositions.get(id);
  if (!prev || !RENDER_INTERPOLATION) return { r: current.r, c: current.c };
  const dt = (performance.now() - state.lastTickTime) / TICK_MS;
  const t = Math.max(0, Math.min(1, dt));
  // Wrap-aware horizontal interpolation
  const cols = state.data.cols;
  let dc = current.c - prev.c;
  if (dc > 1) dc -= cols;
  if (dc < -1) dc += cols;
  const c = prev.c + dc * t;
  const r = lerp(prev.r, current.r, t);
  // Normalize to [0, cols)
  const cn = ((c % cols) + cols) % cols;
  return { r, c: cn };
}

function draw() {
  if (!state.data) { requestAnimationFrame(draw); return; }
  state.mouthPhase = (state.mouthPhase + 0.15) % (Math.PI * 2);

  const d = state.data;
  const cell = state.cell;
  ctx.fillStyle = '#050714';
  ctx.fillRect(0, 0, canvas.width, canvas.height);

  drawMaze(d, cell);
  drawAlgorithmOverlays(d, cell);
  drawPlayer(d, cell);
  drawGhosts(d, cell);

  requestAnimationFrame(draw);
}

function drawMaze(d, cell) {
  const rows = d.rows, cols = d.cols;
  const lines = d.maze.split('\n');
  ctx.strokeStyle = '#3454d1';
  ctx.lineWidth = 2;
  for (let r = 0; r < rows; r++) {
    const row = lines[r] || '';
    for (let c = 0; c < cols; c++) {
      const ch = row[c] || '#';
      const x = c * cell, y = r * cell;
      if (ch === '#') {
        ctx.fillStyle = '#0d1240';
        ctx.fillRect(x, y, cell, cell);
        ctx.strokeStyle = '#2640aa';
        ctx.strokeRect(x + 1, y + 1, cell - 2, cell - 2);
      } else if (ch === '-') {
        ctx.fillStyle = '#3a3f6e';
        ctx.fillRect(x, y + cell * 0.4, cell, cell * 0.2);
      } else if (ch === '.') {
        ctx.fillStyle = '#fff1a6';
        ctx.beginPath();
        ctx.arc(x + cell/2, y + cell/2, cell * 0.08, 0, Math.PI * 2);
        ctx.fill();
      } else if (ch === 'o') {
        ctx.fillStyle = '#ffd34a';
        const pulse = 0.18 + 0.05 * Math.sin(performance.now() / 200);
        ctx.beginPath();
        ctx.arc(x + cell/2, y + cell/2, cell * pulse, 0, Math.PI * 2);
        ctx.fill();
      }
    }
  }
}

function drawAlgorithmOverlays(d, cell) {
  if (!state.showPaths && !state.showVisited) return;

  for (const g of d.ghosts) {
    const color = GHOST_COLORS[g.kind] || '#fff';
    if (state.showVisited && g.visited && g.visited.length) {
      ctx.fillStyle = color + '22';
      for (const [r, c] of g.visited) {
        ctx.fillRect(c * cell + 2, r * cell + 2, cell - 4, cell - 4);
      }
    }
    if (state.showPaths && g.path && g.path.length >= 2) {
      ctx.strokeStyle = color + 'aa';
      ctx.lineWidth = 3;
      ctx.beginPath();
      ctx.moveTo(g.path[0][1] * cell + cell/2, g.path[0][0] * cell + cell/2);
      for (let i = 1; i < g.path.length; i++) {
        ctx.lineTo(g.path[i][1] * cell + cell/2, g.path[i][0] * cell + cell/2);
      }
      ctx.stroke();
    }
  }
}

function drawPlayer(d, cell) {
  const pos = getDrawPosition('player', { r: d.player.r, c: d.player.c });
  const x = pos.c * cell + cell / 2;
  const y = pos.r * cell + cell / 2;
  const radius = cell * 0.42;
  let mouth = (Math.sin(state.mouthPhase) + 1) * 0.25 + 0.05;
  if (d.powerups.godmode > 0) {
    ctx.shadowColor = '#b388ff';
    ctx.shadowBlur = 18;
  }

  let dirAng = 0;
  switch (d.player.dir) {
    case 'UP': dirAng = -Math.PI / 2; break;
    case 'DOWN': dirAng = Math.PI / 2; break;
    case 'LEFT': dirAng = Math.PI; break;
    case 'RIGHT': default: dirAng = 0; break;
  }
  ctx.fillStyle = d.powerups.godmode > 0 ? '#caa5ff' : '#ffd34a';
  ctx.beginPath();
  ctx.moveTo(x, y);
  ctx.arc(x, y, radius, dirAng + mouth, dirAng - mouth + Math.PI * 2);
  ctx.closePath();
  ctx.fill();
  ctx.shadowBlur = 0;
}

function drawGhosts(d, cell) {
  for (const g of d.ghosts) {
    const id = 'ghost-' + g.id;
    const pos = getDrawPosition(id, { r: g.r, c: g.c });
    const x = pos.c * cell + cell / 2;
    const y = pos.r * cell + cell / 2;
    const radius = cell * 0.40;
    const baseColor = GHOST_COLORS[g.kind] || '#fff';
    const color = g.frightened ? '#3464ff' : baseColor;

    // Body
    ctx.fillStyle = color;
    ctx.beginPath();
    ctx.arc(x, y - 2, radius, Math.PI, 0, false);
    ctx.lineTo(x + radius, y + radius);
    // wavy bottom
    const teeth = 4;
    const w = (radius * 2) / teeth;
    for (let i = 0; i < teeth; i++) {
      const px = x + radius - i * w - w / 2;
      ctx.lineTo(px, y + radius * 0.7);
      ctx.lineTo(px - w / 2, y + radius);
    }
    ctx.lineTo(x - radius, y + radius);
    ctx.closePath();
    ctx.fill();

    // Eyes
    ctx.fillStyle = '#ffffff';
    ctx.beginPath(); ctx.arc(x - radius * 0.35, y - 2, radius * 0.22, 0, Math.PI * 2); ctx.fill();
    ctx.beginPath(); ctx.arc(x + radius * 0.35, y - 2, radius * 0.22, 0, Math.PI * 2); ctx.fill();
    ctx.fillStyle = '#0d1240';
    ctx.beginPath(); ctx.arc(x - radius * 0.30, y - 1, radius * 0.10, 0, Math.PI * 2); ctx.fill();
    ctx.beginPath(); ctx.arc(x + radius * 0.40, y - 1, radius * 0.10, 0, Math.PI * 2); ctx.fill();
  }
}

// ----- Input ---------------------------------------------------------------
const KEY_TO_DIR = {
  'ArrowUp':'UP', 'KeyW':'UP',
  'ArrowDown':'DOWN', 'KeyS':'DOWN',
  'ArrowLeft':'LEFT', 'KeyA':'LEFT',
  'ArrowRight':'RIGHT', 'KeyD':'RIGHT',
};

window.addEventListener('keydown', (e) => {
  if (KEY_TO_DIR[e.code]) {
    state.desiredDir = KEY_TO_DIR[e.code];
    e.preventDefault();
  } else if (e.code === 'Space') {
    state.paused = !state.paused;
    e.preventDefault();
  } else if (e.code === 'KeyR') {
    resetGame();
  }
});

document.getElementById('cheatForm').addEventListener('submit', async (e) => {
  e.preventDefault();
  const code = ui.cheatInput.value.trim();
  if (!code) return;
  ui.cheatInput.value = '';
  try {
    const r = await postJSON('/api/cheat-input', { code });
    if (r.ok) {
      ui.cheatStatus.textContent = `Cheat activated: ${r.effect.toUpperCase()}`;
      ui.cheatStatus.className = 'status success';
    } else {
      ui.cheatStatus.textContent = `No cheat matched in "${code}"`;
      ui.cheatStatus.className = 'status error';
    }
    setTimeout(() => { ui.cheatStatus.textContent = ''; ui.cheatStatus.className = 'status'; }, 1800);
  } catch (e) { console.error(e); }
});

document.getElementById('submitForm').addEventListener('submit', async (e) => {
  e.preventDefault();
  const name = (ui.playerName.value || 'Anonymous').trim();
  const r = await postJSON('/api/submit-score', { name });
  renderLeaderboard(r);
});

document.getElementById('restartBtn').addEventListener('click', resetGame);

ui.showPaths.addEventListener('change', () => state.showPaths = ui.showPaths.checked);
ui.showVisited.addEventListener('change', () => state.showVisited = ui.showVisited.checked);

async function resetGame() {
  hideGameOver();
  const json = await postJSON('/api/reset');
  state.prevPositions = new Map();
  state.newPositions = new Map();
  state.desiredDir = 'NONE';
  onState(json);
}

function renderLeaderboard(data) {
  ui.leaderboard.innerHTML = '';
  for (const e of data.leaderboard || []) {
    const li = document.createElement('li');
    li.textContent = `${e.name} — ${e.score} (${e.pellets} pellets)`;
    ui.leaderboard.appendChild(li);
  }
}

// ----- Init ---------------------------------------------------------------
async function init() {
  const json = await getJSON('/api/state');
  resizeBoard(json.rows, json.cols);
  onState(json);
  // Pre-populate prevPositions so the first tick doesn't snap
  state.prevPositions = new Map(state.newPositions);

  const lb = await getJSON('/api/leaderboard');
  renderLeaderboard(lb);

  setInterval(tick, TICK_MS);
  requestAnimationFrame(draw);
}

init().catch(e => {
  console.error('init failed', e);
  document.body.insertAdjacentHTML('beforeend',
    `<pre style="color:#ff8888;padding:16px;">Failed to connect to backend: ${e}</pre>`);
});
