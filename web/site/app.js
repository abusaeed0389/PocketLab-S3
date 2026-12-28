// Pages and tools. Every value shown in a tool comes from the connected device.
(function () {
  const PL = window.PL, t = PL.t;
  const app = document.getElementById('view');
  const native = !!window.AndroidBle;
  const release = window.PL_RELEASE;
  const data = { wifi: null, ble: null, wifiBusy: false, bleBusy: false, visible: true, gpio: null, i2c: null, spi: null, uart: '', uartOn: false, baud: '115200', keys: null, self: null, info: null, found: [], searching: false, errors: {}, pwm: 50 };
  let timers = {}, poll = 0;

  const PAGES = ['home', 'features', 'hardware', 'connect', 'ble', 'wifi', 'gpio', 'tools', 'flash', 'sim', 'download', 'docs', 'guide', 'faq', 'about'];
  const hidden = native ? ['flash', 'download'] : [];

  // tiny DOM builder: h('div.card#id', {onclick}, child, 'text')
  function h(sel, attrs, ...kids) {
    const [name, id] = sel.split('#');
    const [tag, ...cls] = name.split('.');
    const el = document.createElement(tag || 'div');
    if (id) el.id = id;
    if (cls.length) el.className = cls.join(' ');
    for (const k in attrs || {}) {
      const v = attrs[k];
      if (k.startsWith('on')) el[k] = v;
      else if (v === true) el.setAttribute(k, '');
      else if (v !== false && v != null) el.setAttribute(k, v);
    }
    for (const c of kids.flat()) if (c != null && c !== false) el.append(c);
    return el;
  }
  const card = (title, ...kids) => h('section.card', {}, title ? h('h2', {}, title) : null, ...kids);
  const note = (text) => h('p.note', {}, text);
  const link = (href, text, cls) => h('a' + (cls || ''), { href, target: href.startsWith('http') ? '_blank' : null, rel: 'noopener' }, text);
  const size = (n) => (n > 1048576 ? (n / 1048576).toFixed(1) + ' MB' : Math.ceil(n / 1024) + ' KB');
  const ready = () => PL.device.status === 'ok';
  const needs = (prefix) => h('dl.needs', {}, h('dt', {}, t('t.req')), h('dd', {}, t(prefix + '.req')), h('dt', {}, t('t.how')), h('dd', {}, t(prefix + '.use')));
  const errorOf = (key) => (data.errors[key] ? h('p.error', { role: 'alert' }, t('err.' + data.errors[key])) : null);
  const button = (label, onclick, off, cls) => h('button.btn' + (cls || '.btn-secondary'), { type: 'button', onclick, disabled: !!off }, label);
  const table = (heads, rows, cls) => h('table' + (cls || '.stack'), {},
    h('thead', {}, h('tr', {}, heads.map((x) => h('th', { scope: 'col' }, x)))),
    h('tbody', {}, rows.map((r) => h('tr', {}, r.map((c, i) => h('td', { 'data-label': heads[i] }, c))))));
  const specs = (rows) => h('table', {}, h('tbody', {}, rows.map(([k, v]) => h('tr', {}, h('th', { scope: 'row' }, k), h('td', {}, v)))));
  function codeBlock(text) {
    const b = button(t('doc.copy'), () => {
      const ok = () => { b.textContent = t('doc.copied'); setTimeout(() => (b.textContent = t('doc.copy')), 1500); };
      const fallback = () => {                       // file:// and older WebViews have no clipboard API
        const a = h('textarea', {}); a.value = text; document.body.append(a); a.select();
        if (document.execCommand('copy')) ok();
        a.remove();
      };
      if (navigator.clipboard) navigator.clipboard.writeText(text).then(ok, fallback); else fallback();
    });
    return h('div.code', {}, h('pre', { tabindex: 0 }, h('code', {}, text)), b);
  }
  const wide = () => matchMedia('(min-width: 900px)').matches;
  const FEATURES = [['wifi', 'wifi.req'], ['ble', 'ble.req'], ['gpio', 'gpio.req'], ['tools', 'i2c.req'], ['tools', 'ir.req'], ['connect', 'conn.blehelp']];
  const gate = () => (ready() ? null : h('p.gate', {}, t('conn.needfirst') + ' ', link('#connect', t('nav.connect'))));

  // one request with a timeout, tracked per tool
  function request(key, msg, ms) {
    delete data.errors[key];
    clearTimeout(timers[key]);
    timers[key] = setTimeout(() => { data.errors[key] = 'timeout'; data[key + 'Busy'] = false; render(); }, ms || 6000);
    PL.send(msg);
  }
  const done = (key) => { clearTimeout(timers[key]); delete data.errors[key]; };

  const CMD_KEY = { 'wifi.scan': 'wifi', 'ble.scan': 'ble', 'ble.adv': 'ble', 'gpio.read': 'gpio', 'gpio.write': 'gpio', 'i2c.scan': 'i2c', 'spi.test': 'spi', 'uart.start': 'uart', 'uart.send': 'uart', 'uart.stop': 'uart', 'ir.keys': 'ir', 'ir.send': 'ir', selftest: 'self', info: 'info' };
  let nets = [], devs = [];
  PL.onMessage((m) => {
    switch (m.ev) {
      case 'wifi.scanning': nets = []; return;
      case 'wifi.net': nets.push(m); return;
      case 'wifi.done': data.wifi = nets; data.wifiBusy = false; done('wifi'); break;
      case 'ble.scanning': devs = []; return;
      case 'ble.dev': devs.push(m); return;
      case 'ble.done': data.ble = devs.sort((a, b) => b.rssi - a.rssi); data.bleBusy = false; done('ble'); break;
      case 'ble.adv': data.visible = m.on; done('ble'); break;
      case 'gpio': data.gpio = m; done('gpio'); if (document.activeElement && document.activeElement.type === 'range') return; break;
      case 'i2c': data.i2c = m.addresses; done('i2c'); break;
      case 'spi': data.spi = m; done('spi'); break;
      case 'uart.open': data.uartOn = true; done('uart'); break;
      case 'uart.closed': data.uartOn = false; done('uart'); break;
      case 'uart.data': {
        data.uart = (data.uart + m.data).slice(-3000);
        const box = document.getElementById('uartlog');
        if (box) { box.textContent = data.uart; box.scrollTop = box.scrollHeight; }
        return;
      }
      case 'ir.keys': data.keys = m.keys; done('ir'); break;
      case 'ir.sent': done('ir'); data.irSent = m.index; break;
      case 'selftest': data.self = m; done('self'); break;
      case 'info': data.info = m; done('info'); break;
      case 'error': {
        const key = CMD_KEY[m.cmd];
        if (key) { clearTimeout(timers[key]); data.errors[key] = m.code; data[key + 'Busy'] = false; }
        break;
      }
    }
    if (!PL.device.needPin) render();
  });

  const views = {
    home: () => [
      h('div.hero', {},
        h('div', {}, h('h1', {}, t('home.title')), h('p.lead', {}, t('home.sub')),
          h('div.row', {}, link('#connect', t('home.connect'), '.btn.btn-primary'), link('simulator.html', t('home.sim'), '.btn.btn-secondary')),
          note(t('home.status'))),
        h('figure', {}, h('img', { src: 'preview.png', alt: t('home.shot'), width: 594, height: 415 }), h('figcaption', {}, t('home.cap')))),
      h('section.section', {}, h('h2', {}, t('home.what')),
        h('ul.rows', {}, FEATURES.map(([to], i) => h('li', {}, h('div', {}, h('h3', {}, t('feat.' + i)), h('p', {}, t('feat.' + i + 'd'))),
          h('a.btn.btn-ghost', { href: '#' + to, 'aria-label': `${t('home.open')}: ${t('feat.' + i)}` }, t('home.open')))))),
      h('section.section', {}, h('h2', {}, t('home.start')), h('ol', {}, [0, 1, 2, 3, 4].map((i) => h('li', {}, t('guide.' + i)))),
        h('div.row', {}, link('#docs', t('home.docs'), '.btn.btn-secondary'), native ? null : link('#download', t('home.downloads'), '.btn.btn-ghost'))),
    ],
    features: () => [h('h1', {}, t('feat.title')),
      table([t('feat.name'), t('feat.does'), t('t.req')], FEATURES.map(([to, req], i) => [link('#' + to, t('feat.' + i)), t('feat.' + i + 'd'), t(req)]))],
    hardware: () => {
      const pins = [[12, 'SCK'], [11, 'MOSI'], [9, 'DC'], [8, 'RST'], [7, 'BL'], [4, 'Up'], [5, 'Down'], [6, 'Left'], [15, 'Right'], [16, 'OK'], ['48/38', 'Back'], [17, 'Buzzer'], [18, 'IR TX'], [21, 'IR RX'], [39, 'R'], [40, 'G'], [41, 'B'], [13, 'SDA'], [14, 'SCL'], [42, 'Out / TX'], [47, 'In / RX'], [2, 'Analog']];
      return [h('h1', {}, t('hw.title')),
        table([t('hw.part'), t('hw.note')], [0, 1, 2, 3, 4, 5, 6].map((i) => [t('hw.' + i), t('hw.' + i + 'd')])),
        h('section.section', {}, h('h2', {}, t('hw.pins')),
          h('table.pinmap', {}, h('thead', {}, h('tr', {}, h('th', { scope: 'col' }, t('hw.func')), h('th.num', { scope: 'col' }, 'GPIO'))),
            h('tbody', {}, pins.map(([n, s]) => h('tr', {}, h('td.mono', { lang: 'en' }, s), h('td.num', {}, String(n)))))),
          note(t('hw.case')))];
    },
    connect: () => {
      const d = PL.device;
      const out = [h('h1', {}, t('conn.title'))];
      out.push(card(t(d.status === 'ok' ? 'conn.ok' : d.status === 'busy' ? 'conn.busy' : 'conn.none'),
        d.info ? h('p', {}, `${d.info.name} · ${d.info.fw} · ${d.via.toUpperCase()}`) : null,
        d.status === 'busy' && !d.needPin ? h('div.spinner', { 'aria-label': t('loading') }) : null,
        d.needPin ? h('form.formrow', { onsubmit: (e) => { e.preventDefault(); PL.auth(e.target.pin.value.trim()); } },
          h('label.field', {}, t('conn.pin'), h('input.mono', { name: 'pin', inputmode: 'numeric', maxlength: 6, pattern: '[0-9]{6}', required: true, autocomplete: 'off' })),
          h('button.btn.btn-primary', {}, t('conn.pinsend'))) : null,
        d.error ? h('p.error', { role: 'alert' }, t('err.' + d.error)) : null,
        d.status !== 'none' ? button(t('conn.off'), PL.disconnect) : null));
      if (d.status === 'none') {
        if (native) {
          out.push(card('Bluetooth', note(t('conn.blehelp')), button(t('conn.search'), () => { data.found = []; data.searching = true; PL.nativeScan(); render(); }, data.searching, '.btn-primary'),
            data.searching ? h('div.spinner') : null,
            h('ul.list', {}, data.found.map((f) => h('li', {}, button(`${f.name || t('t.noname')} · ${f.address} · ${f.rssi} dBm`, () => PL.nativeConnect(f.address))))),
            data.searching === null && !data.found.length ? note(t('conn.nofound')) : null));
        } else {
          out.push(h('div.grid', {},
            card('USB', note(t(PL.can.usb() ? 'conn.usbhelp' : 'conn.nousb')), button(t('conn.usb'), PL.connectUsb, !PL.can.usb(), PL.can.usb() ? '.btn-primary' : '')),
            card('Bluetooth', note(t(PL.can.ble() ? 'conn.blehelp' : 'conn.noble')), button(t('conn.ble'), PL.connectBle, !PL.can.ble(), PL.can.usb() ? '' : '.btn-primary'))));
        }
      }
      return out;
    },
    ble: () => [h('h1', {}, t('ble.title')), gate(), card(null, h('p', {}, t('ble.desc')), needs('ble'),
      h('label.check', {}, h('input', { type: 'checkbox', checked: data.visible, disabled: !ready(), onchange: (e) => request('ble', { cmd: 'ble.adv', on: e.target.checked ? 1 : 0 }) }), t('ble.visible')), note(t('ble.note')),
      button(t(data.bleBusy ? 't.scanning' : data.ble ? 't.again' : 't.scan'), () => { data.bleBusy = true; request('ble', { cmd: 'ble.scan' }, 15000); render(); }, !ready() || data.bleBusy, '.btn-primary'),
      data.bleBusy ? h('div.spinner') : null, errorOf('ble'),
      data.ble ? h('p', {}, t(data.ble.length ? 't.found' : 't.empty', { n: data.ble.length })) : null,
      h('ul.list', {}, (data.ble || []).map((d) => h('li', {}, h('strong', {}, d.name || t('t.noname')), h('span', {}, `${d.address} · ${d.rssi} dBm`))))) ],
    wifi: () => [h('h1', {}, t('wifi.title')), gate(), card(null, h('p', {}, t('wifi.desc')), needs('wifi'),
      button(t(data.wifiBusy ? 't.scanning' : data.wifi ? 't.again' : 't.scan'), () => { data.wifiBusy = true; request('wifi', { cmd: 'wifi.scan' }, 30000); render(); }, !ready() || data.wifiBusy, '.btn-primary'),
      data.wifiBusy ? h('div.spinner') : null, errorOf('wifi'),
      data.wifi ? h('p', {}, t(data.wifi.length ? 't.found' : 't.empty', { n: data.wifi.length })) : null,
      h('ul.list', {}, (data.wifi || []).map((n) => h('li', {}, h('strong', {}, n.ssid || t('t.hidden')),
        h('span', {}, `${t('wifi.signal')} ${n.rssi} dBm · ${t('wifi.channel')} ${n.channel} · ${n.security}`), h('span.mono', {}, n.bssid))))) ],
    gpio: () => {
      const g = data.gpio, busy = data.uartOn;
      const level = (v) => (v == null || v < 0 ? '--' : t(v ? 'high' : 'low'));
      const write = (p) => request('gpio', p);
      return [h('h1', {}, t('gpio.title')), gate(), card(null, h('p', {}, t('gpio.desc')), needs('gpio'), errorOf('gpio'),
        h('div.stats', {}, [[t('gpio.in'), level(g && g.in47)], [t('gpio.out'), level(g && g.out42)], [t('gpio.adc'), g ? `${g.adc2} · ${g.mv2} mV` : '--'],
          [t('gpio.btn'), g ? ['↑', '↓', '←', '→', 'OK', 'Back'].filter((_, i) => g.buttons[i]).join(' ') || '·' : '--']].map(([k, v]) => h('div', {}, h('small', {}, k), h('b', {}, v)))),
        h('div.row', {}, button(t('high'), () => write({ cmd: 'gpio.write', value: 1 }), !ready() || busy), button(t('low'), () => write({ cmd: 'gpio.write', value: 0 }), !ready() || busy)),
        h('label.field', {}, t('gpio.pwm'), h('input', { type: 'range', min: 0, max: 100, value: data.pwm, disabled: !ready() || busy, onchange: (e) => { data.pwm = e.target.value; write({ cmd: 'gpio.write', percent: +data.pwm }); e.target.blur(); } })))];
    },
    tools: () => {
      const off = !ready();
      const info = data.info || PL.device.info;
      return [h('h1', {}, t('nav.tools')), gate(), h('div.grid', {},
        card(t('i2c.title'), needs('i2c'), button(t('t.scan'), () => request('i2c', { cmd: 'i2c.scan' }), off), errorOf('i2c'),
          data.i2c ? h('p.mono', {}, data.i2c.length ? data.i2c.map((a) => '0x' + a.toString(16).toUpperCase().padStart(2, '0')).join('  ') : t('t.empty')) : null),
        card(t('spi.title'), needs('spi'), button(t('spi.run'), () => request('spi', { cmd: 'spi.test' }), off || data.uartOn), errorOf('spi'),
          data.spi ? h('p', {}, t('spi.result', { n: data.spi.matched, t: data.spi.total })) : null),
        card(t('uart.title'), needs('uart'),
          h('div.formrow', {}, h('label.field', {}, t('uart.baud'), h('select.mono', { onchange: (e) => (data.baud = e.target.value) }, ['9600', '19200', '38400', '57600', '115200'].map((b) => h('option', { selected: b === data.baud }, b)))),
            data.uartOn ? button(t('uart.stop'), () => request('uart', { cmd: 'uart.stop' }), off) : button(t('uart.start'), () => { data.uart = ''; request('uart', { cmd: 'uart.start', baud: +data.baud }); }, off)),
          h('pre.log#uartlog', { 'aria-live': 'polite', tabindex: 0 }, data.uart),
          h('form.formrow', { onsubmit: (e) => { e.preventDefault(); PL.send({ cmd: 'uart.send', data: e.target.text.value + '\n' }); e.target.reset(); } },
            h('label.field', {}, t('uart.text'), h('input.mono', { name: 'text', maxlength: 120 })), h('button.btn.btn-secondary', { disabled: off || !data.uartOn }, t('uart.send'))), errorOf('uart')),
        card(t('ir.title'), needs('ir'), button(t('ir.load'), () => request('ir', { cmd: 'ir.keys' }), off), errorOf('ir'),
          h('div.row', {}, (data.keys || []).map((k, i) => button(k + (data.irSent === i ? ' ✓' : ''), () => request('ir', { cmd: 'ir.send', index: i }), off)))),
        card(t('self.title'), needs('self'), button(t('self.run'), () => request('self', { cmd: 'selftest' }), off), errorOf('self'),
          data.self ? h('ul.list', {}, ['flash', 'psram', 'heap', 'i2cBus', 'buttonsReleased'].map((k) => h('li', {}, h('strong', {}, t('self.' + k)), h('span.' + (data.self[k] ? 'good' : 'error'), {}, t(data.self[k] ? 'pass' : 'fail'))))) : null),
        card(t('info.title'), button(t('info.get'), () => request('info', { cmd: 'info' }), off), errorOf('info'),
          ready() && info ? specs(['name', 'fw', 'board', 'chip', 'mhz', 'flashMB', 'psramMB', 'heapKB', 'tempC', 'uptime'].map((k) => [t('info.' + k), String(info[k])])) : null),
        card(t('nfc.title'), h('p', {}, t('nfc.body'))),
        card(t('usbh.title'), h('p', {}, t('usbh.body'))))];
    },
    flash: () => {
      const out = [h('h1', {}, t('flash.title'))];
      const fw = release && release.firmware;
      if (!('serial' in navigator)) out.push(h('p.gate', {}, t('flash.unsupported')));
      if (!fw) return [...out, card(null, h('p', {}, t('flash.none')))];
      let board = 'v11';
      const holder = h('div');
      const ok = h('input', { type: 'checkbox', onchange: () => { go.disabled = !ok.checked || !('serial' in navigator); holder.replaceChildren(); } });
      const radio = (id) => h('label.check', {}, h('input', { type: 'radio', name: 'board', checked: id === board, onchange: () => { board = id; holder.replaceChildren(); } }), h('span', {}, t('flash.' + id), h('small', {}, t('flash.version', { v: release.version, s: size(fw[id].size) }))));
      const go = button(t('flash.go'), () => {
        if (!window.confirm(t('flash.ask'))) return;
        PL.disconnect();                                  // free the serial port for the installer
        if (!document.getElementById('espwt')) document.head.append(h('script#espwt', { type: 'module', src: 'https://unpkg.com/esp-web-tools@10.1.0/dist/web/install-button.js?module' }));
        holder.replaceChildren(h('esp-web-install-button', { manifest: fw[board].manifest }, h('button.btn.btn-primary', { slot: 'activate' }, t('flash.btn'))));
      }, true, '.btn-primary');
      out.push(card(null, needs2('flash.req'), h('h2', {}, t('flash.board')), radio('v11'), radio('v10'), h('label.check', {}, ok, h('span', {}, t('flash.confirm'))), go, holder, note(t('flash.help'))));
      return out;
    },
    download: () => {
      const apk = release && release.apk;
      const stl = ['front_shell', 'rear_shell', 'display_bezel', 'navigation_pad', 'individual_buttons'];
      return [h('h1', {}, t('dl.title')),
        card('PocketLab S3 APK', apk ? [specs([[t('dl.version'), release.version], [t('dl.size'), size(apk.size)], [t('dl.date'), release.date], [t('dl.type'), t(release.channel === 'release' ? 'dl.release' : 'dl.debug')]]),
          h('div.row', {}, h('a.btn.btn-primary', { href: apk.url, download: 'PocketLab-S3.apk' }, t('dl.apk')), release.notesUrl ? link(release.notesUrl, t('dl.notes'), '.btn.btn-ghost') : null)] : h('p', {}, t('dl.none')), note(t('dl.how'))),
        h('section.section', {}, h('h2', {}, t('dl.stl')), h('ul.rows', {}, stl.map((n) => h('li', {}, h('div.mono', { lang: 'en' }, n + '.stl'),
          h('a.btn.btn-secondary', { href: `stl/${n}.stl`, download: true, 'aria-label': `${t('dl.get')}: ${n}` }, t('dl.get'))))))];
    },
    docs: () => {
      const parts = [
        ['arch', t('doc.arch'), [h('p', {}, t('doc.archb'))]],
        ['protocol', t('doc.proto'), [h('p', {}, t('doc.protob')), codeBlock('{"cmd":"auth","pin":"123456"}\n{"cmd":"wifi.scan"}\n{"cmd":"gpio.write","percent":50}\n{"cmd":"uart.start","baud":115200}')]],
        ['build', t('doc.build'), [h('p', {}, t('doc.buildb')), codeBlock('python3 tools/check_pins.py\nsh tools/build_wasm.sh\nnode web/build.mjs')]],
        ['safety', t('doc.safety'), [h('p', {}, t('doc.safetyb'))]],
      ];
      return [h('h1', {}, t('doc.title')), h('div.docs', {},
        h('nav.toc', { 'aria-label': t('doc.toc') }, parts.map(([id, title]) => link('#docs/' + id, title))),
        h('div', {}, parts.map(([id, title, body], i) => h('div.doc', {},
          h('details#doc-' + id, { open: wide() || i === 0 }, h('summary', {}, title), ...body),
          h('a.anchor', { href: '#docs/' + id, 'aria-label': `${t('doc.link')}: ${title}` }, '#'))),
          note(t('doc.source'))))];
    },
    guide: () => [h('h1', {}, t('guide.title')), h('ol', {}, [0, 1, 2, 3, 4].map((i) => h('li', {}, t('guide.' + i))))],
    faq: () => [h('h1', {}, t('faq.title')), [0, 1, 2, 3, 4].map((i) => h('div.doc', {}, h('details#faq-' + i, {}, h('summary', {}, t('faq.q' + i)), h('p', {}, t('faq.a' + i)))))],
    about: () => [h('h1', {}, t('about.title')), h('p.lead', {}, t('about.body')),
      h('section.section', {}, h('h2', {}, t('dev.title')), h('h3', { lang: 'en' }, t('dev.name')), h('p', {}, t('dev.role')),
        h('h3', {}, t('dev.projects')), h('div.row', {}, link('https://isaeedx.vercel.app', t('dev.portfolio'), '.btn.btn-primary'), link('https://github.com/abusaeed0389/PocketLab-S3', t('dev.repo'), '.btn.btn-secondary')))],
  };
  const needs2 = (key) => h('dl.needs', {}, h('dt', {}, t('t.req')), h('dd', {}, t(key)));

  const page = () => { const p = location.hash.slice(1).split('/')[0]; return PAGES.includes(p) && !hidden.includes(p) ? p : 'home'; };

  function render() {
    const p = page();
    if (p === 'sim') { location.href = 'simulator.html'; return; }
    // keep what the user is typing across re-renders
    const a = document.activeElement, typing = a && a.name && app.contains(a) ? { name: a.name, value: a.value } : null;
    if (p === 'flash' && app.dataset.page === 'flash' && app.querySelector('esp-web-install-button')) return;
    const y = window.scrollY, same = app.dataset.page === p;
    // keep opened/closed sections across re-renders
    const open = same ? [...app.querySelectorAll('details[id]')].map((d) => [d.id, d.open]) : [];
    app.dataset.page = p;
    app.replaceChildren(...[views[p]()].flat(3).filter(Boolean));
    for (const [id, v] of open) { const d = document.getElementById(id); if (d) d.open = v; }
    if (typing) { const el = app.querySelector(`[name="${typing.name}"]`); if (el) { el.value = typing.value; el.focus(); } }
    window.scrollTo(0, same ? y : 0);
    for (const l of document.querySelectorAll('#side a, #menu a, #tabs a')) {
      if (l.getAttribute('href') === '#' + p) l.setAttribute('aria-current', 'page'); else l.removeAttribute('aria-current');
    }
    const more = document.querySelector('#tabs button');
    if (document.querySelector('#menu [aria-current]')) more.setAttribute('aria-current', 'true'); else more.removeAttribute('aria-current');
    const s = document.getElementById('status'), d = PL.device;
    const state = ready() ? 'on' : d.status === 'busy' ? 'busy' : d.error ? 'fail' : '';
    s.className = 'status ' + state;
    s.textContent = t(state === 'on' ? 'conn.ok' : state === 'busy' ? 'conn.busy' : state === 'fail' ? 'conn.err' : 'conn.none');
    // one primary action per view: the header button steps aside where the page has its own
    document.getElementById('cta').hidden = ready() || !['features', 'hardware', 'docs', 'guide', 'faq'].includes(p);
  }
  function jump() {
    const sub = location.hash.split('/')[1], d = sub && document.getElementById('doc-' + sub);
    if (d) { d.open = true; d.scrollIntoView(); }
  }

  function buildNav() {
    const side = document.getElementById('side'), tabs = document.getElementById('tabs'), menu = document.getElementById('menu');
    const item = (p) => h('a', { href: p === 'sim' ? 'simulator.html' : '#' + p }, t('nav.' + p));
    const list = PAGES.filter((p) => !hidden.includes(p));
    const main = ['home', 'connect', 'wifi', 'ble'];
    side.replaceChildren(...list.map(item));
    PL.applyLang();
    tabs.replaceChildren(...main.map(item), h('button', { type: 'button', 'aria-expanded': 'false', onclick: (e) => { menu.hidden = !menu.hidden; e.target.setAttribute('aria-expanded', String(!menu.hidden)); } }, t('nav.more')));
    menu.replaceChildren(...list.filter((p) => !main.includes(p)).map(item));
    menu.hidden = true;
    document.getElementById('foot').replaceChildren(h('p', {}, t('about.body')),
      h('nav', { 'aria-label': t('ui.footer') }, ['docs', 'guide', 'faq', 'about'].map((p) => link('#' + p, t('nav.' + p)))),
      h('p', {}, t('dev.role')));
  }
  const closeMenu = () => { document.getElementById('menu').hidden = true; const b = document.querySelector('#tabs button'); b.setAttribute('aria-expanded', 'false'); return b; };
  addEventListener('keydown', (e) => { if (e.key === 'Escape' && !document.getElementById('menu').hidden) closeMenu().focus(); });

  document.addEventListener('pl:native', (e) => {
    const m = e.detail;
    if (m.type === 'found' && !data.found.some((f) => f.address === m.address)) data.found.push(m);
    if (m.type === 'scanEnd' && data.searching) data.searching = null;
    render();
  });
  document.addEventListener('pl:device', () => {
    if (PL.device.status === 'none') Object.assign(data, { wifi: null, ble: null, wifiBusy: false, bleBusy: false, gpio: null, uartOn: false, info: null, self: null, i2c: null, spi: null, keys: null, searching: false, errors: {} }), Object.values(timers).forEach(clearTimeout);
    render();
  });
  document.addEventListener('pl:lang', () => {
    // Bengali and English lines differ in height, so hold on to the element being read, not the pixel offset
    const list = () => [...app.querySelectorAll('h1, h2, h3, p, li, tr, summary, label')];
    const top = document.querySelector('header').offsetHeight;
    const i = window.scrollY ? list().findIndex((el) => el.getBoundingClientRect().top >= top) : -1;
    const before = i < 0 ? 0 : list()[i].getBoundingClientRect().top;
    buildNav(); render();
    const el = i < 0 ? null : list()[i];
    if (el) window.scrollBy(0, el.getBoundingClientRect().top - before);
  });
  addEventListener('hashchange', () => { closeMenu(); render(); jump(); });
  poll = setInterval(() => { if (ready() && page() === 'gpio' && !document.hidden) PL.send({ cmd: 'gpio.read' }); }, 1000);
  document.getElementById('lang').onclick = PL.toggleLang;
  buildNav(); PL.applyLang(); render(); jump();
})();
