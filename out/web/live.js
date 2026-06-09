// Live in-browser quadtree via WASM + canvas.
// The slider rebuilds the quadtree from the PRISTINE original pixels on every
// move — never from the previous (already-blocky) result — by calling the same
// C core (quadtree_process) that the CLI uses, compiled to WebAssembly.

const canvas   = document.getElementById('canvas');
const ctx      = canvas.getContext('2d');
const slider   = document.getElementById('slider');
const fileInput= document.getElementById('file');
const sThresh  = document.getElementById('s-threshold');
const sDims    = document.getElementById('s-dims');
const sLeaves  = document.getElementById('s-leaves');
const sRatio   = document.getElementById('s-ratio');

const MIN_SIZE = 2;          // matches the CLI default (src/main.c)
const BYTES_PER_LEAF = 5;    // rough .qt cost: ~2 struct/flag bytes + 3 RGB

// --- state -----------------------------------------------------------------
let wasmReady  = false;
let pristine   = null;       // Uint8ClampedArray, untouched original RGBA
let imgW = 0, imgH = 0;

// --- WASM readiness ---------------------------------------------------------
// quadtree.js is a non-modularized Emscripten build exposing a global `Module`.
// It may or may not have finished initializing by the time this script runs,
// so handle both: hook onRuntimeInitialized, and check calledRun as a fallback.
function onWasmReady() {
  wasmReady = true;
  if (pristine) render();          // image may have loaded before WASM was ready
}

if (typeof Module !== 'undefined' && Module.calledRun) {
  onWasmReady();
} else {
  // Module exists (script tag already ran) but runtime not up yet.
  const prev = (typeof Module !== 'undefined' && Module.onRuntimeInitialized) || null;
  Module.onRuntimeInitialized = () => { if (prev) prev(); onWasmReady(); };
}

// --- image loading ----------------------------------------------------------
function loadImage(src) {
  const img = new Image();
  img.onload = () => {
    imgW = img.naturalWidth;
    imgH = img.naturalHeight;
    canvas.width  = imgW;
    canvas.height = imgH;

    // Draw to an offscreen canvas to grab raw RGBA, then keep a pristine copy.
    const off = document.createElement('canvas');
    off.width = imgW; off.height = imgH;
    const octx = off.getContext('2d');
    octx.drawImage(img, 0, 0);
    pristine = octx.getImageData(0, 0, imgW, imgH).data.slice(); // copy

    sDims.textContent = `${imgW} × ${imgH}`;
    render();
  };
  img.onerror = () => console.error('Failed to load image:', src);
  img.src = src;
}

// --- the hot path: copy pristine -> WASM, process, copy back, draw ----------
function render() {
  if (!wasmReady || !pristine) return;

  const threshold = Number(slider.value);
  const nBytes    = imgW * imgH * 4;

  const ptr = Module._malloc(nBytes);
  try {
    // pristine RGBA -> WASM heap
    Module.HEAPU8.set(pristine, ptr);

    const leaves = Module.ccall(
      'quadtree_process', 'number',
      ['number', 'number', 'number', 'number', 'number'],
      [ptr, imgW, imgH, threshold, MIN_SIZE]
    );

    // processed RGBA back out (subarray is a view; ImageData needs a copy)
    const out = Module.HEAPU8.subarray(ptr, ptr + nBytes);
    const imgData = new ImageData(new Uint8ClampedArray(out), imgW, imgH);
    ctx.putImageData(imgData, 0, 0);

    // stats readout
    sThresh.textContent = threshold;
    sLeaves.textContent = leaves.toLocaleString();
    const origBytes = imgW * imgH * 3;
    const estQt     = leaves * BYTES_PER_LEAF;
    sRatio.textContent = estQt > 0 ? (origBytes / estQt).toFixed(1) + '×' : '—';
  } finally {
    Module._free(ptr);   // always paired with the _malloc above
  }
}

// --- slider: throttle to one render per animation frame ---------------------
let queued = false;
slider.addEventListener('input', () => {
  if (queued) return;
  queued = true;
  requestAnimationFrame(() => { queued = false; render(); });
});

fileInput.addEventListener('change', (e) => {
  const f = e.target.files[0];
  if (f) loadImage(URL.createObjectURL(f));
});

// Default image so the page is useful without a manual upload.
loadImage('original.png');
