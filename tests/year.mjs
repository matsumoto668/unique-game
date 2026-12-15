import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import vm from 'node:vm';

const packRoot = 'art-assets/pack';
const json = file => JSON.parse(fs.readFileSync(path.join(packRoot, file), 'utf8'));
const manifest = json('manifest.json');
const areas = manifest.map_list.map(entry => json(entry.path));
const conditionNames = [...new Set(areas.flatMap(map => [
  ...Object.values(map.variants).flatMap(variant => variant.requires),
  ...map.exits.concat(map.interactions).flatMap(entry => entry.requires ? [entry.requires] : [])
]))].sort();
const module = new WebAssembly.Module(fs.readFileSync('build/new-moon.wasm'));
assert.deepEqual(WebAssembly.Module.imports(module), []);
const inst = () => {
  const c = new WebAssembly.Instance(module, {}).exports;
  c._initialize();
  return c;
};
let c = inst();
const read = address => {
  const data = new Uint32Array(c.memory.buffer);
  let value = '';
  for (let i = address / 4; data[i]; i++) value += String.fromCodePoint(data[i]);
  return value;
};
const save = (ptr, size) => Uint8Array.from(new Uint8Array(c.memory.buffer, ptr, size));
const copy = (ptr, data) => new Uint8Array(c.memory.buffer, ptr, data.length).set(data);
const map = () => areas[c.stat(27)];
const place = () => [c.stat(5), c.stat(6)];
const granted = name => Boolean(c.world_condition(conditionNames.indexOf(name) + 1));

const html = fs.readFileSync('play.html','utf8');
assert.ok(html.length > 4_000_000, 'offline page contains the supplied art pack');
const script = html.split('<script>')[1].split('</script>')[0];
new vm.Script(script);
assert.doesNotMatch(script, /__WASM_BASE64__|__PIXEL_PACK__|__YEAR_UI__|__PIXEL_RENDERER__/);
const oldFixture = process.argv[2];
if (oldFixture) {
  const old = new WebAssembly.Instance(new WebAssembly.Module(fs.readFileSync(oldFixture)), {}).exports;
  old._initialize(); old.start(0,0,73); old.interact(); old.sleep();
  const oldSave = Uint8Array.from(new Uint8Array(old.memory.buffer, old.save_buffer(), old.save_size()));
  assert.equal(c.save_size(), oldSave.length);
  copy(c.load_buffer(),oldSave);
  assert.equal(c.load(),1);
  assert.equal(c.stat(0),3);
  assert.equal(c.stat(13),1);
}

c.start(1,0,76);
assert.equal(map().id,'week1');
assert.deepEqual(place(),[15,9]);
assert.equal(c.interact(),21);
assert.equal(c.stat(23),1);
for (let i=0;i<12;i++) c.move(-1,0);
for (let i=0;i<6;i++) c.move(0,-1);
c.turn(0,1);c.tool(1);c.use();c.tool(2);c.use();
for(let day=2;day<=5;day++){if(day!==2&&day!==5)c.use();c.sleep();}
assert.ok(c.cell(3,4)&512,'legacy crops mature after the usual four nights');

for(let i=0;i<3;i++)c.sleep();
assert.equal(c.stat(18),1);
assert.equal(c.year_begin(),1);
assert.equal(c.stat(0),9);
assert.equal(map().id,'farmhouse_in');
assert.equal(c.stat(23),1);

function routeTo(goal) {
  const region=map(), [w,h]=region.size;
  const pathKeys=new Set(region.exits.filter(x=>x.kind==='path').map(x=>String(x.cell)));
  const start=place(), queue=[[start,[]]], seen=new Set([String(start)]);
  while(queue.length) {
    const [at,path]=queue.shift();
    if(String(at)===String(goal)) return path;
    for(const move of [[0,1],[-1,0],[0,-1],[1,0]]){
      const next=[at[0]+move[0],at[1]+move[1]], key=String(next);
      if(next[0]<0||next[1]<0||next[0]>=w||next[1]>=h||seen.has(key)||pathKeys.has(key)||(c.cell(...next)&1024)) continue;
      queue.push([next,[...path,move]]);seen.add(key);
    }
  }
  return null;
}
function walkSteps(steps) {for(const move of steps)c.move(...move);}
function moveTo(goal) {const steps=routeTo(goal);assert.ok(steps,`${map().id}: route to ${goal} from ${place()}`);walkSteps(steps);assert.deepEqual(place(),goal);}
function cross(name, expect=1) {
  const index=map().exits.findIndex(exit=>exit.to===name);
  assert.ok(index>=0,`${map().id} has an exit to ${name}`);
  const [x,y]=map().exits[index].cell;
  const targets=[place(),[x,y],[x-1,y],[x+1,y],[x,y-1],[x,y+1]].filter(at=>Math.abs(at[0]-x)+Math.abs(at[1]-y)<=1);
  const steps=targets.map(routeTo).filter(Boolean).sort((a,b)=>a.length-b.length)[0];
  assert.ok(steps,`${map().id}: reachable threshold to ${name}`);
  walkSteps(steps);
  assert.equal(c.world_enter(index),expect,`exit to ${name}`);
  if (expect===1) assert.equal(map().id,name);
}
function open(point) {
  const list=map().interactions, index=list.findIndex(p=>p.id===point);
  assert.ok(index>=0,`point ${point} on ${map().id}`);
  const approach=list[index].approach.map(at=>[at,routeTo(at)]).filter(([,route])=>route);
  approach.sort((a,b)=>a[1].length-b[1].length);
  assert.ok(approach.length,`route to ${point}`);
  moveTo(approach[0][0]);
  c.world_event(index);
  return read(c.label(0,0));
}
function midnightTo(day) {while(c.stat(0)<day)c.sleep();}

cross('farm');
let crops=0;
for(let x=0;x<map().size[0];x++)for(let y=0;y<map().size[1];y++) if(c.cell(x,y)&512)crops++;
assert.ok(crops>0,'the original mature crop was moved to the full farm');
assert.equal(granted('bridge_repaired'),false);
assert.equal(c.cell(16,10)&1024,1024,'damaged farm bridge blocks the approach to the woods');
cross('station');cross('station_in');cross('station');cross('plaza');
cross('store_in');cross('plaza');cross('clinic_lane');cross('clinic_in');cross('clinic_lane');cross('rest_in');cross('clinic_lane');
cross('lin_in');cross('clinic_lane');cross('residential');
cross('hsu_in',-1);c.world_guest(3);cross('hsu_in');cross('residential');
c.world_guest(4);cross('cheng_in');cross('residential');cross('plaza');cross('estates');cross('villa_in');
const snapshot=save(c.save_buffer(),c.save_size()), extra=save(c.year_save(),c.year_size());
const state=place();
c=inst();copy(c.load_buffer(),snapshot);copy(c.year_load_buffer(),extra);
assert.equal(c.year_load(),1);assert.equal(map().id,'villa_in');assert.deepEqual(place(),state);

midnightTo(29);assert.equal(c.stat(28),1);assert.ok(granted('summer_open'));
cross('farm');cross('plaza');cross('clinic_lane');cross('riverside');
assert.match(open('basket_after_rain'),/水門/);
cross('harbor');c.world_guest(1);cross('cai_in');cross('harbor');
assert.match(open('fisher_photo'),/照片/);
cross('riverside');cross('woods');c.world_guest(2);cross('wu_in');cross('woods');cross('waterway');
assert.match(open('sluice_marks'),/記號/);
assert.match(open('old_gate_parts'),/零件/);
assert.match(open('flood_debris'),/清通/);
assert.ok(granted('sluice_repaired'));cross('riverside');

midnightTo(57);assert.equal(c.stat(28),2);
cross('farm');cross('plaza');assert.match(open('photo_demonstration'),/工程/);
c.world_choice(3,2);assert.equal(c.stat(32),2);
midnightTo(106);assert.equal(c.stat(28),3);assert.ok(granted('winter_day22'));
cross('farm');cross('plaza');cross('estates');cross('harbor');
assert.match(open('winter_lighting'),/亮/);assert.match(open('finish_year'),/日記/);
midnightTo(113);assert.equal(c.stat(28),0);assert.equal(c.stat(30),2);
console.log('PASS: original C loop/save, offline bundle, year migration, collision and doors, invitation locks, seasonal progression, river shortcut and first-year ending');
