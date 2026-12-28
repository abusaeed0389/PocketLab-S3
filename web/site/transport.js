// One device link over Web Serial, Web Bluetooth or the Android app's native BLE bridge.
(function () {
  const PL = window.PL;
  const SERVICE = '6e400001-b5a3-f393-e0a9-e50e24dcca9e';
  const RX = '6e400002-b5a3-f393-e0a9-e50e24dcca9e';
  const TX = '6e400003-b5a3-f393-e0a9-e50e24dcca9e';
  const handlers = new Set();
  let link = null, buffer = '', helloTimer = 0;
  const state = (PL.device = { status: 'none', via: '', info: null, needPin: false, error: '' });

  PL.can = {
    usb: () => !window.AndroidBle && 'serial' in navigator,
    ble: () => !!window.AndroidBle || !!(navigator.bluetooth && navigator.bluetooth.requestDevice),
  };
  PL.onMessage = (fn) => { handlers.add(fn); return () => handlers.delete(fn); };
  const changed = () => document.dispatchEvent(new Event('pl:device'));
  const emit = (m) => handlers.forEach((fn) => fn(m));

  function receive(text) {
    buffer += text;
    let at;
    while ((at = buffer.indexOf('\n')) >= 0) {
      const line = buffer.slice(0, at).trim();
      buffer = buffer.slice(at + 1);
      if (!line.startsWith('{')) continue;            // boot log noise
      let m;
      try { m = JSON.parse(line); } catch (e) { continue; }
      if (m.ev === 'hello') { clearTimeout(helloTimer); Object.assign(state, { status: 'ok', needPin: false, info: m, error: '' }); changed(); }
      else if (m.ev === 'error' && (m.code === 'auth_required' || m.code === 'bad_pin' || m.code === 'locked')) {
        clearTimeout(helloTimer);
        Object.assign(state, { needPin: true, error: m.code === 'auth_required' ? '' : m.code }); changed();
      }
      emit(m);
    }
    if (buffer.length > 4000) buffer = '';
  }

  function lost(error) {
    const old = link;
    link = null; buffer = ''; clearTimeout(helloTimer);
    if (old) Promise.resolve(old.close()).catch(() => {});
    Object.assign(state, { status: 'none', via: '', info: null, needPin: false, error: error || '' });
    changed();
  }

  PL.send = async (obj) => {
    if (!link) return false;
    try { await link.write(JSON.stringify(obj) + '\n'); return true; }
    catch (e) { lost('lost'); return false; }
  };

  function opened(via) {
    Object.assign(state, { status: 'busy', via, error: '' }); changed();
    let tries = 0;
    const hello = () => {
      if (!link) return;
      if (tries++ > 3) return lost('timeout');
      PL.send({ cmd: 'hello' });
      helloTimer = setTimeout(hello, 1500);
    };
    helloTimer = setTimeout(hello, via === 'usb' ? 2000 : 300);   // the board may reset when the port opens
  }

  PL.connectUsb = async () => {
    let port;
    try {
      port = await navigator.serial.requestPort();
      lost();
      await port.open({ baudRate: 115200 });
      await port.setSignals({ dataTerminalReady: false, requestToSend: false });
    } catch (e) {
      if (e.name !== 'NotFoundError') lost('failed');
      return;
    }
    const writer = port.writable.getWriter(), reader = port.readable.getReader(), dec = new TextDecoder(), enc = new TextEncoder();
    const mine = {
      write: (s) => writer.write(enc.encode(s)),
      close: async () => { try { await reader.cancel(); reader.releaseLock(); writer.releaseLock(); await port.close(); } catch (e) { /* unplugged */ } },
    };
    link = mine; opened('usb');
    (async () => {
      try {
        for (;;) {
          const { value, done } = await reader.read();
          if (done) break;
          receive(dec.decode(value, { stream: true }));
        }
      } catch (e) { /* cable removed */ }
      if (link === mine) lost('lost');
    })();
  };

  PL.connectBle = async () => {
    try {
      const device = await navigator.bluetooth.requestDevice({ filters: [{ services: [SERVICE] }] });
      lost();
      Object.assign(state, { status: 'busy', via: 'ble' }); changed();
      const gatt = await device.gatt.connect();
      const service = await gatt.getPrimaryService(SERVICE);
      const rx = await service.getCharacteristic(RX), tx = await service.getCharacteristic(TX);
      const dec = new TextDecoder(), enc = new TextEncoder();
      tx.addEventListener('characteristicvaluechanged', (e) => receive(dec.decode(e.target.value, { stream: true })));
      await tx.startNotifications();
      let queue = Promise.resolve();
      link = {
        write: (s) => (queue = queue.catch(() => {}).then(async () => {
          const b = enc.encode(s);
          for (let i = 0; i < b.length; i += 20) await rx.writeValueWithResponse(b.slice(i, i + 20));
        })),
        close: () => device.gatt.disconnect(),
      };
      const mine = link;
      device.addEventListener('gattserverdisconnected', () => { if (link === mine) lost('lost'); });
      opened('ble');
    } catch (e) {
      if (e.name !== 'NotFoundError') lost(e.name === 'SecurityError' ? 'permission' : 'failed');
    }
  };

  // Android app: native code does the BLE work and calls PL.fromNative(...).
  PL.nativeScan = () => { lost(); window.AndroidBle.scan(); };
  PL.nativeConnect = (address) => { Object.assign(state, { status: 'busy', via: 'ble', error: '' }); changed(); window.AndroidBle.connect(address); };
  PL.fromNative = (m) => {
    if (m.type === 'found' || m.type === 'scanEnd') document.dispatchEvent(new CustomEvent('pl:native', { detail: m }));
    else if (m.type === 'connected') { link = { write: (s) => window.AndroidBle.write(s), close: () => window.AndroidBle.disconnect() }; opened('ble'); }
    else if (m.type === 'data') receive(m.text);
    else if (m.type === 'lost') lost('lost');
    else if (m.type === 'error') { lost(m.code); document.dispatchEvent(new CustomEvent('pl:native', { detail: { type: 'scanEnd' } })); }
  };

  PL.disconnect = () => lost();
  PL.auth = (pin) => PL.send({ cmd: 'auth', pin });
})();
