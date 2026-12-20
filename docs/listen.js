'use strict';
const player = document.querySelector('.player');
const toggle = document.querySelector('#toggle');
const position = document.querySelector('.scrub input');
const canvas = document.querySelector('canvas');
const modes = document.querySelectorAll('.modes button');
const message = document.querySelector('#message');
const description = message.textContent;
const clips = new Map();
let context, source, start, frame, peaks, selected = 'dry', loading = false;

function draw() {
  const g = canvas.getContext('2d');
  const bars = Math.floor(canvas.clientWidth / 4);
  const w = canvas.width / bars;
  g.clearRect(0, 0, canvas.width, canvas.height);
  for (let i = 0; i < bars; i++) {
    const a = Math.floor(i * peaks.length / bars);
    const b = Math.ceil((i + 1) * peaks.length / bars);
    const height = Math.max(4, 110 * Math.max(...peaks.subarray(a,b)));
    g.fillStyle = i / bars < position.valueAsNumber / Number(position.max) ? '#74f3da' : '#66889d';
    g.fillRect(i * w, (116 - height) / 2, w * .62, height);
  }
}
function stop() {
  cancelAnimationFrame(frame);
  if (source) {
    source.onended = null;
    source.stop();
    source.disconnect();
    source = null;
  }
  toggle.setAttribute('aria-label','Play sample');
  toggle.querySelector('path').setAttribute('d','M6 3L21 12 6 21Z');
}
function tick() {
  position.valueAsNumber = Math.max(0, context.currentTime - start);
  draw();
  frame = requestAnimationFrame(tick);
}
function play() {
  stop();
  if (position.valueAsNumber >= Number(position.max)) position.value = 0;
  source = context.createBufferSource();
  source.buffer = clips.get(selected);
  source.connect(context.destination);
  source.onended = () => { stop(); position.value = 0; draw(); };
  start = context.currentTime - position.valueAsNumber;
  source.start(0, position.valueAsNumber);
  toggle.setAttribute('aria-label','Pause sample');
  toggle.querySelector('path').setAttribute('d','M5 4H10V20H5ZM14 4H19V20H14Z');
  tick();
}
async function load() {
  if (loading) return;
  loading = true;
  try {
    context ??= new AudioContext();
    await Promise.all(Array.from(modes, async button => {
      const key = button.dataset.file;
      const response = await fetch(key + '.mp3');
      if (!response.ok) throw Error('Missing sample');
      clips.set(key, await context.decodeAudioData(await response.arrayBuffer()));
    }));
    const samples = clips.get('dry').getChannelData(0);
    peaks = new Float32Array(1200);
    for (let i=0; i<samples.length; i++) {
      const j = Math.floor(i * peaks.length / samples.length);
      peaks[j] = Math.max(peaks[j], Math.abs(samples[i]));
    }
    const max = Math.max(...peaks, .001);
    peaks = peaks.map(n => Math.sqrt(n / max));
    position.max = Math.min(...Array.from(clips.values(), b => b.duration));
    player.hidden = false;
    message.textContent = description;
    draw();
    new ResizeObserver(draw).observe(canvas);
  } catch {
    message.textContent = 'Audio preview unavailable. ';
    const retry = document.createElement('button');
    retry.textContent = 'Retry';
    retry.onclick = load;
    message.append(retry);
  } finally { loading = false; }
}
toggle.onclick = async () => {
  if (source) return stop();
  try {
    await context.resume();
    play();
    message.textContent = description;
  } catch {
    stop();
    message.textContent = 'Allow audio playback in this browser and try again.';
  }
};
position.oninput = () => source ? play() : draw();
for (const button of modes) button.onclick = () => {
  selected = button.dataset.file;
  for (const option of modes) option.setAttribute('aria-pressed', String(option === button));
  if (source) play();
};
window.addEventListener('pagehide', stop);
load();
