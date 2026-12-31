// Run with node tests/telemetry.cjs (Node 18+).
const assert = require('node:assert/strict');
const fs = require('node:fs');
const vm = require('node:vm');
const html = fs.readFileSync(__dirname + '/../ControlCenterV2/Dashboard.h', 'utf8');
const script = html.split('<script>')[1].split('</script>')[0];
const elements = {};
const ctx = new Proxy({}, {get: () => () => {}});
const document = {
  getElementById(id) {
    return elements[id] ??= {
      style: {setProperty() {}},
      getContext: () => ctx,
      addEventListener(event, fn) { this[event] = fn; }
    };
  }
};
let socket;
const timers = new Map();
class WebSocket {
  constructor(url) {
    assert.equal(url, 'ws://board:81/ws');
    socket = this;
  }
  send(value) { this.sent = value; }
  close() { this.onclose(); }
}
const page = {
  document, WebSocket, location: {hostname:'board'}, AbortController, URLSearchParams,
  fetch: async url => ({ok:true, text: async () => 'token'}),
  setTimeout(fn, ms) { timers.set(fn, ms); return fn; },
  clearTimeout(fn) { timers.delete(fn); }
};
(async () => {
  await vm.runInNewContext(script, page);
  socket.onopen();
  assert.equal(socket.sent, 'token');
  function update(mode, extras = {}) {
    socket.onmessage({data: JSON.stringify({mode, color:'00ff00', brightness:'60',
      uptime:90061, cpu:240, heap:327680, ram:245760, psram:8388608, psramTotal:8388608,
      appBytes:1048576, appCapacity:3145728, flash:16777216, ota:true, remaining:42, ...extras})});
  }
  update('solid');
  assert.equal(elements.appPercent.textContent, '33.3%');
  assert.equal(elements.appBytes.textContent, '1.00 MiB of 3.00 MiB used');
  assert.equal(elements.internalMeter.value, 25);
  assert.equal(elements.externalPercent.textContent, '0.0%');
  update('solid', {psramTotal:0, psram:0, ram:0, appCapacity:0});
  assert.equal(elements.externalBytes.textContent, 'Unavailable');
  assert.equal(elements.internalPercent.textContent, '100.0%');
  assert.equal(elements.appPercent.textContent, '—');
  assert.equal(elements.ota.textContent, 'Unlocked (42s)');
  assert.equal(elements.uptime.textContent, "1d 01:01:01");
  assert.equal(elements.cpu.textContent, "240 MHz");
  assert.equal(elements.apply.disabled, false);
  assert.equal(elements.mode.value, 'solid');
  elements.mode.value = 'pulse';
  elements.mode.input();
  update('off');
  assert.equal(elements.mode.value, 'pulse');
  await elements.apply.onclick();
  update('flow');
  assert.equal(elements.mode.value, 'flow');
  const original = socket;
  [...timers.keys()][0]();
  assert.equal(elements.connection.textContent, 'Disconnected');
  assert.deepEqual([...timers.values()], [1000]);
  await [...timers.keys()][0]();
  assert.notEqual(socket, original);
  let reads = 0;
  page.fetch = async url => {
    assert.equal(url, '/api/device');
    reads++;
    return {ok:true, json:async () => ({model:'ESP32-S3', revision:'v0.2', slot:'app1'})};
  };
  await elements.device.ontoggle();
  assert.equal(reads, 0);
  elements.device.open = true;
  await elements.device.ontoggle();
  assert.equal(reads, 1);
  assert.equal(elements.model.textContent, 'ESP32-S3');
  assert.equal(elements.revision.textContent, 'v0.2');
  assert.equal(elements.slot.textContent, 'app1');
  page.fetch = async () => ({ok:false});
  await elements.device.ontoggle();
  assert.equal(elements.model.textContent, '—');
  assert.match(elements.deviceStatus.textContent, /unavailable/);
  console.log('Telemetry and device information checks passed');
})();
