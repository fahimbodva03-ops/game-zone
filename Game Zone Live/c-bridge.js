// c-bridge.js - runs the C program (game.wasm) inside the browser.
// It gives the page the same api(cmd) function that used to talk to server.js.

let _cReady = null;
let _cInput = new Uint8Array(0);
let _cOutput = '';
let _cMem = null;
let _cRun = null;

function _loadC() {
  if (_cReady) return _cReady;
  _cReady = (async () => {
    const dec = new TextDecoder();
    const view = () => new DataView(_cMem.buffer);
    const wasi = {
      fd_write(fd, iovs, n, nw) {
        const v = view(); let total = 0;
        for (let i = 0; i < n; i++) {
          const ptr = v.getUint32(iovs + i * 8, true), len = v.getUint32(iovs + i * 8 + 4, true);
          if (fd === 1) _cOutput += dec.decode(new Uint8Array(_cMem.buffer, ptr, len));
          total += len;
        }
        v.setUint32(nw, total, true); return 0;
      },
      fd_read(fd, iovs, n, nr) {
        const v = view(); let total = 0;
        if (fd === 0) {
          for (let i = 0; i < n && _cInput.length; i++) {
            const ptr = v.getUint32(iovs + i * 8, true), len = v.getUint32(iovs + i * 8 + 4, true);
            const k = Math.min(len, _cInput.length);
            new Uint8Array(_cMem.buffer, ptr, k).set(_cInput.subarray(0, k));
            _cInput = _cInput.subarray(k); total += k;
          }
        }
        v.setUint32(nr, total, true); return 0;
      },
      clock_time_get(id, prec, out) { view().setBigUint64(out, BigInt(Date.now()) * 1000000n, true); return 0; },
      random_get(ptr, len) { crypto.getRandomValues(new Uint8Array(_cMem.buffer, ptr, len)); return 0; },
      environ_sizes_get(a, b) { const v = view(); v.setUint32(a, 0, true); v.setUint32(b, 0, true); return 0; },
      args_sizes_get(a, b) { const v = view(); v.setUint32(a, 0, true); v.setUint32(b, 0, true); return 0; },
      environ_get() { return 0; }, args_get() { return 0; },
      fd_close() { return 0; }, fd_seek() { return 70; },
      fd_fdstat_get(fd, out) { const v = view(); v.setUint8(out, fd < 3 ? 2 : 0); v.setUint16(out + 2, 0, true); return 0; },
      fd_prestat_get() { return 8; }, fd_prestat_dir_name() { return 8; },
      proc_exit() {}
    };
    const imports = { wasi_snapshot_preview1: new Proxy(wasi, { get: (t, k) => t[k] || (() => 52) }) };
    const bytes = await (await fetch('game.wasm')).arrayBuffer();
    const { instance } = await WebAssembly.instantiate(bytes, imports);
    _cMem = instance.exports.memory;
    if (instance.exports._initialize) instance.exports._initialize();
    _cRun = instance.exports.runCommand;
  })();
  return _cReady;
}

async function api(cmd) {
  try {
    await _loadC();
    _cInput = new TextEncoder().encode(cmd + '\n');
    _cOutput = '';
    _cRun();
    const line = _cOutput.split('\n')[0].trim();
    if (!line) throw new Error('No answer from the C program');
    return line.split('|');
  } catch (e) {
    toast('Could not run the C program: ' + e.message);
    return null;
  }
}
