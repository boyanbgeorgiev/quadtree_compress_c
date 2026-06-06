const slider    = document.getElementById('slider');
const imgRecon  = document.getElementById('img-recon');
const sThresh   = document.getElementById('s-threshold');
const sLeaves   = document.getElementById('s-leaves');
const sQtBytes  = document.getElementById('s-qtbytes');
const sRatio    = document.getElementById('s-ratio');
const sPsnr     = document.getElementById('s-psnr');

fetch('stats.json')
  .then(r => r.json())
  .then(data => {
    const entries = data.entries;

    slider.min   = 0;
    slider.max   = entries.length - 1;
    slider.value = 0;

    function update(i) {
      const e = entries[i];
      imgRecon.src      = e.file;
      sThresh.textContent  = e.threshold;
      sLeaves.textContent  = e.leaves.toLocaleString();
      sQtBytes.textContent = (e.qt_bytes / 1024).toFixed(1) + ' KB';
      sRatio.textContent   = e.ratio.toFixed(1) + '×';
      sPsnr.textContent    = e.psnr === null ? '∞' : e.psnr.toFixed(1) + ' dB';
    }

    slider.addEventListener('input', () => update(Number(slider.value)));
    update(0);
  })
  .catch(err => {
    console.error('Failed to load stats.json:', err);
    document.body.insertAdjacentHTML('beforeend',
      '<p style="color:#f44;margin-top:1rem">Error loading stats.json — ' +
      'serve this folder over HTTP (python3 -m http.server), not file://</p>');
  });
