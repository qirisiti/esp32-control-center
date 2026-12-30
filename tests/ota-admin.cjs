// Run with node tests/ota-admin.cjs
const assert = require('node:assert/strict');
const vm = require('node:vm');
const html = require('node:fs').readFileSync(__dirname + '/../ControlCenterV2/OtaAdmin.h', 'utf8');
const script = html.split('<script>')[1].split('</script>')[0];
let now = 0;
const elements = {};
const document = {
  getElementById(id) {
    assert.ok(html.includes('id="' + id + '"'));
    return elements[id] ??= {
      dataset:{}, setAttribute(){},
      style:{setProperty(key, value){this[key] = value;}}
    };
  }
};
const page = {document,performance:{now:()=>now},confirm:()=>false,
  AbortController,setInterval(){},setTimeout(){},clearTimeout(){},
  fetch:async()=>({ok:false})};
vm.runInNewContext(script, page);
page.update({open:true,remaining:1800,duration:3600});
assert.equal(elements.clock.textContent,'00:30:00');
assert.equal(elements.dial.style['--arc'],'50%');
now += 1000;
page.render();
assert.equal(elements.clock.textContent,'00:29:59');
page.update({open:true,remaining:1,duration:300});
now += 1000;
page.render();
assert.equal(elements.status.dataset.state,'unknown');
page.update({open:false,remaining:0,duration:300});
assert.equal(elements.state.textContent,'Locked');
page.update({open:true,remaining:-1,duration:0});
assert.equal(elements.detail.textContent,'No automatic timeout');
assert.equal(elements.clock.textContent,'');
now += 11000;
page.render();
assert.equal(elements.status.dataset.state,'unknown');
elements.access.elements = {minutes:{value:'0'}};
assert.equal(elements.access.onsubmit({submitter:{value:'unlock'}}),false);
assert.equal(elements.access.onsubmit({submitter:{value:'lock'}}),true);
console.log('OTA admin checks passed');
