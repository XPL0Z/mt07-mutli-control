// Phone interface: shows the state sent by the ESP32 and asks for a position.
{
const POLL_MS = 300, TIMEOUT_MS = 2000, MAX_FAILURES = 2;
const DOUBLE_TAP_MS = 350;  // a glove often taps twice: do not reverse the move
const app = document.getElementById('app');
const button = document.getElementById('go');
// White copy of the state, folded over the black one
const flap = document.getElementById('base').cloneNode(true);
flap.id = 'flap';
flap.setAttribute('aria-hidden', 'true');
for (const element of flap.querySelectorAll('[aria-live],[role]')) {
  element.removeAttribute('aria-live');
  element.removeAttribute('role');
}
document.getElementById('base').after(flap);
const calm = matchMedia('(prefers-reduced-motion: reduce)');

let plate = null;       // last state received
let online = false;
let failures = 0;
let sending = false;    // a request from the button is in progress
let sendFailed = false;
let pressedAt = -Infinity;
let requestId = 0;      // to ignore answers older than the last press
let fold = null;        // 0: white layer open (visible), 90: folded (hidden)

// At rest, the sensor may disagree with the last request (plate moved or stuck).
const inSync = () => plate.state === 'moving' || plate.magnet === plate.targetVisible;
// Same rule as the physical button: reverse a move, else leave the real position.
const nextVisible = () => plate.state === 'moving' ? !plate.targetVisible : !plate.magnet;

async function call(path, method = 'GET') {
  const abort = new AbortController();
  const timer = setTimeout(() => abort.abort(), TIMEOUT_MS);
  try {
    const answer = await fetch(path, {method, signal: abort.signal, cache: 'no-store'});
    if (!answer.ok) throw new Error(answer.status);
    return method === 'GET' ? await answer.json() : null;
  } finally {
    clearTimeout(timer);
  }
}

async function refresh() {
  const id = requestId;
  try {
    const answer = await call('/api/plate');
    if (id !== requestId) return;
    plate = answer;
    online = true;
    failures = 0;
  } catch {
    if (++failures >= MAX_FAILURES) online = false;
  }
  render();
}

async function poll() {
  if (!document.hidden && !sending) await refresh();
  setTimeout(poll, POLL_MS);
}

async function press() {
  if (!online || sending || performance.now() - pressedAt < DOUBLE_TAP_MS) return;
  pressedAt = performance.now();
  requestId++;
  sending = true;
  sendFailed = false;
  try {
    await call('/api/plate?visible=' + (nextVisible() ? 1 : 0), 'POST');
  } catch {
    sendFailed = true;
  }
  await refresh();
  sending = false;
}

function view() {
  if (!online) {
    return {state: 'offline', color: '#cfc8c5', title: 'Hors ligne', go: 'Attends', what: 'reconnexion en cours',
      note: 'Rapproche-toi et vérifie le WiFi MT07\u2011Plaque.'};
  }
  const moving = plate.state === 'moving';
  const [go, what] = moving ? ['Inverser', 'le mouvement'] : [nextVisible() ? 'Montrer' : 'Cacher', 'la plaque'];
  const same = {go, what, color: plate.magnet ? '#ffffff' : '#161413'};
  if (plate.state === 'jammed') {
    return {...same, state: 'jammed', color: '#ff4a2b', title: 'Bloquée',
      note: (plate.magnet ? 'Elle est restée visible.' : 'Elle n’est pas revenue.') + ' Dégage-la, puis appuie.'};
  }
  if (moving) {
    return {...same, state: 'moving', title: plate.targetVisible ? 'Revient' : 'Se cache', note: 'Éloigne les doigts de la plaque.'};
  }
  if (!inSync()) return {...same, state: 'desync', title: 'À vérifier', note: 'Désynchronisée : le capteur ne confirme plus la position.'};
  return {...same, state: plate.state, title: plate.magnet ? 'Visible' : 'Cachée',
    note: sendFailed ? 'Commande peut-être perdue. Vérifie la plaque, puis réessaie.'
      : plate.servo ? 'Confirmée par le capteur.' : 'Le servo reste coupé jusqu’au prochain appui.'};
}

function render() {
  if (!online && failures < MAX_FAILURES) return;  // first load: keep the page's own text
  const now = view();
  const texts = {title: now.title, note: now.note, go: now.go, what: now.what};
  for (const element of document.querySelectorAll('[data-t]')) {
    const text = texts[element.dataset.t];
    if (element.textContent !== text) element.textContent = text;
  }
  app.dataset.state = now.state;
  // Black button on the white screen, white button everywhere else
  app.dataset.look = ['visible', 'desync'].includes(now.state) && plate.magnet ? 'visible' : '';
  // aria-disabled and not disabled: the button must keep the keyboard focus
  button.setAttribute('aria-disabled', !online);
  document.querySelector('meta[name=theme-color]')?.setAttribute('content', now.color);
}

// The white layer folds up like the plate. At rest, the sensor decides.
let last = performance.now();
function animate(now) {
  if (plate) {
    const goal = (plate.state === 'moving' ? plate.targetVisible : plate.magnet) ? 0 : 90;
    if (fold === null) fold = goal;  // first state: nothing moved, so no animation
    const step = calm.matches ? 90 : Math.min(now - last, 100) / 20;
    fold += Math.max(-step, Math.min(step, goal - fold));
    flap.style.clipPath = `inset(0 0 ${(fold / .9).toFixed(1)}% 0)`;
  }
  last = now;
  requestAnimationFrame(animate);
}

button.addEventListener('click', press);
requestAnimationFrame(animate);
poll();
}
