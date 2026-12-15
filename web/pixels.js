const pixelPack = __PIXEL_PACK__;
const artIndex = pixelPack.manifest.assets;
const seasons = ['spring','summer','autumn','winter'];
const seasonNames = ['春','夏','秋','冬'];
const crops = ['wheat','cabbage','carrot','strawberry'];
const toolFrames = ['hoe','plant','water','axe','pick','sickle','rod','sword'];
const legacyActors = {grandma:'grandma', clinic:'doctor', seed_stall:'seed_vendor', animal_stall:'animal_vendor',
  furniture_stall:'furniture_vendor', store_67:'clerk', fisher:'fisher', repair_bridge:'carpenter'};
const panelPortraits = {17:'seed_vendor',18:'animal_vendor',19:'furniture_vendor',20:'doctor',21:'grandma',22:'clerk',23:'fisher',24:'carpenter'};
const images = new Map();
let animation = {action:'idle',when:0};

const activeMap = () => pixelPack.maps[stat(27)];
const isYear = () => stat(26) !== 0;
const activeSeason = () => seasons[stat(28)];
const requires = key => !key || !!c.world_condition(pixelPack.condition[key] ?? -1);

function pngAsset(id) {
  const asset = artIndex[id];
  if (!asset) return null;
  if (!images.has(asset.path)) {
    const image = new Image();
    image.onload = () => {
      if (stage === 'title') art($('cover'), -1);
      if (stage === 'intro') art($('scene'), scene);
    };
    image.src = 'data:image/png;base64,' + pixelPack.images[asset.path];
    images.set(asset.path, image);
  }
  return images.get(asset.path);
}

function assetElement(id, className, caption) {
  const asset = artIndex[id];
  if (!asset) return null;
  const image = document.createElement('img');
  image.className = className;
  image.alt = caption ?? asset.name;
  image.src = pngAsset(id).src;
  return image;
}

function paintImage(ctx, id, x, y, w, h) {
  const image = pngAsset(id);
  if (image?.complete && image.naturalWidth) ctx.drawImage(image, x, y, w, h);
}

function facing(dx, dy) { return pixelPack.manifest.directions_by_delta[`${dx},${dy}`] || 'south'; }
function actorId(gender = stat(23)) { return pixelPack.manifest.player_gender[String(gender)]; }
function setMotion(action) { animation = {action,when:performance.now()}; }

function placeImage(ctx, key, x, y) {
  const asset = artIndex[key];
  if (!asset) return;
  const [w,h] = asset.size;
  const [ax,ay] = asset.anchor || [16,29];
  paintImage(ctx,key, x*32 + 16 - ax, y*32 + 29 - ay, w,h);
}

function paintActor(ctx, key, position, action, direction, elapsed, loop = false) {
  const asset = artIndex[key];
  if (!asset) return;
  const choices = asset.frames[action] || asset.frames.idle;
  const frames = choices[direction] || choices.south;
  const frame = Math.max(0, Math.floor(elapsed / (asset.durations_ms[action] || 120)));
  const [sx,sy,sw,sh] = frames[loop || asset.looping.includes(action) ? frame % frames.length : Math.min(frames.length-1,frame)];
  const [ax,ay] = asset.anchor;
  const image = pngAsset(key);
  if (image?.complete && image.naturalWidth) ctx.drawImage(image,sx,sy,sw,sh, position[0]*32+16-ax, position[1]*32+29-ay,sw,sh);
}

function pixelBackdrop(canvas, index) {
  const ctx = canvas.getContext('2d');
  const w = canvas.width, h = canvas.height;
  const gender = $('gender').value === '1' ? 'f' : 'm';
  const key = ['scene.intro_office.'+gender,'scene.intro_letter.any','scene.intro_parallel.'+gender,
    'scene.intro_train.'+gender,'scene.intro_station.'+gender][index] || 'scene.title_harbor.any';
  const picture = pngAsset(key);
  ctx.imageSmoothingEnabled = false;
  ctx.fillStyle = '#152d34';
  ctx.fillRect(0,0,w,h);
  if (picture?.complete && picture.naturalWidth) {
    const scale = index < 0 ? Math.max(w/picture.width,h/picture.height) : Math.min(w/picture.width,h/picture.height);
    const dw = Math.round(picture.width*scale), dh = Math.round(picture.height*scale);
    ctx.drawImage(picture,Math.floor((w-dw)/2),Math.floor((h-dh)/2),dw,dh);
  }
  if (index < 0) {
    const portrait=pngAsset('portrait.player_'+gender);
    if (portrait?.complete && portrait.naturalWidth) {
      ctx.fillStyle = '#193943'; ctx.fillRect(32,h-132,100,100);
      ctx.drawImage(portrait,40,h-124,84,84);
    }
  }
}

function npcVisible(entry) {
  const now = stat(1);
  if (now < entry.minutes[0] || now >= entry.minutes[1]) return false;
  if (entry.actor === 'actor.grandma') return stat(28) === 0;
  if (entry.actor === 'actor.furniture_vendor') return !requires('not_furniture_day');
  if (entry.actor === 'actor.animal_vendor' || entry.point === 'seed_stall') return !!stat(20);
  if (entry.point === 'sort_seeds') return !stat(20);
  return true;
}

function castOnMap(map) {
  if (map.id !== 'week1') {
    const cast = pixelPack.staging.npc_placements.filter(entry=>entry.map===map.id && npcVisible(entry));
    if (map.id === 'farm' && stat(28) === 0 && stat(29) >= 22 && stat(1) >= 600 && stat(1) < 960)
      cast.push({actor:'actor.grandma',at:[6,6],pose:'sit'});
    if (map.id === 'harbor' && stat(28) === 3 && stat(29) >= 22 && stat(1) >= 960)
      cast.push({actor:'actor.grandma',at:[10,9],pose:'sit'});
    return cast;
  }
  return map.interactions.flatMap(point=>{
    const key = legacyActors[point.id];
    if (!key || (point.minutes && (stat(1)<point.minutes[0] || stat(1)>=point.minutes[1]))) return [];
    if (point.id.endsWith('_stall') && (!stat(20) || (point.id==='furniture_stall' && requires('not_furniture_day')))) return [];
    return [{actor:'actor.'+key,at:point.target}];
  });
}

function grounds(map, variants, season) {
  const [w,h] = map.size;
  const grid = map.layers.ground.map(row=>row.slice());
  for (const variant of variants) for (const change of variant.cells)
    if (change.ground) grid[change.cell[1]][change.cell[0]] = change.ground;
  for (let y=0;y<h;y++) for (let x=0;x<w;x++) {
    const cell = c.cell(x,y), kind = cell & 31;
    if (kind === t.tilled && (map.id === 'week1' || map.id === 'farm' || map.id === 'glasshouse_in'))
      grid[y][x] = cell & 256 ? 'wet_soil' : 'soil';
  }
  return grid;
}

function groundTile(id, season, n) {
  return [`tile.${id}.${season}.${n}`,`tile.${id}.spring.${n}`,'tile.grass.spring.0'].find(key=>artIndex[key]);
}

function visibleObjects(map, variants) {
  const hidden = new Set(variants.flatMap(variant=>variant.hide.map(object=>`${object.layer}:${object.asset}:${object.cell}`)));
  const items = ['floor_detail','objects','overhang'].flatMap(layer=>map.layers[layer].filter(item=>!hidden.has(`${layer}:${item.asset}:${item.cell}`)));
  return items.concat(variants.flatMap(variant=>variant.add)).filter(item=>{
    const [x,y]=item.cell;
    if (map.id === 'week1') {
      const old = map.legacy_tile_ids[y][x];
      return ![t.tree,t.rock,t.weeds].includes(old) || item.layer==='floor_detail' || (c.cell(x,y)&31)===old;
    }
    return !(c.world_removed(x,y) && (item.asset.startsWith('tree.')||['prop.rock','prop.weed','prop.reeds'].includes(item.asset)));
  });
}

function objectKey(item, season, night) {
  const key = item.asset;
  if (key.startsWith('tree.') && artIndex[key+'.'+season]) return key+'.'+season;
  if (!key.startsWith('building.')) return key;
  if (item.state === 'closed' && artIndex[key+'.closed']) return key+'.closed';
  if (night && artIndex[key+'.lit']) return key+'.lit';
  return key;
}

function paintExit(ctx, exit, map) {
  const [x,y]=exit.cell;
  const allowed = map.indoor || requires(exit.requires);
  const px = x*32+16, py=y*32+23;
  ctx.fillStyle = allowed ? '#fff1b5' : '#deb291';
  ctx.beginPath();
  ctx.moveTo(px,py-7);ctx.lineTo(px+6,py);ctx.lineTo(px,py+7);ctx.lineTo(px-6,py);ctx.closePath();ctx.fill();
  ctx.fillStyle = '#443e48';
  ctx.font='bold 10px sans-serif';
  ctx.textAlign='center';
  ctx.fillText(allowed?'E':'×',px,py+3);
  ctx.textAlign='start';
}

function drawPixels() {
  if (stage !== 'play' || !c) return;
  const map = activeMap(), [w,h] = map.size, canvas=$('map');
  if (canvas.width!==w*32 || canvas.height!==h*32) {canvas.width=w*32;canvas.height=h*32;}
  const ctx=canvas.getContext('2d');
  ctx.imageSmoothingEnabled=false;
  const night=stat(1)>=1200 || stat(1)<300, season=activeSeason(), when=performance.now();
  const variants=Object.values(map.variants).filter(variant=>variant.requires.every(requires));
  const ground=grounds(map,variants,season), objects=visibleObjects(map,variants);
  ctx.fillStyle='#263f43';ctx.fillRect(0,0,canvas.width,canvas.height);
  const waterTypes=pixelPack.manifest.terrain_rules.water_ids;
  for (let y=0;y<h;y++) for (let x=0;x<w;x++) {
    const g=ground[y][x], form=(13*x+7*y+x*y)%3;
    paintImage(ctx,groundTile(g,season,waterTypes.includes(g)?(form+Math.floor(tick/2))%3:form),x*32,y*32,32,32);
    if (!waterTypes.includes(g)) for (const [i,[dx,dy]] of [[0,[0,1]],[1,[-1,0]],[2,[1,0]],[3,[0,-1]]]) {
      if (waterTypes.includes(ground[y+dy]?.[x+dx]) && !pixelPack.manifest.terrain_rules.skip_bank_against.includes(g))
        paintImage(ctx,pixelPack.manifest.terrain_rules.bank_ids[i],x*32,y*32,32,32);
    }
    const cell=c.cell(x,y), crop=(cell>>5)&7;
    if (crop && (cell&31)===t.tilled) {
      const growth=(cell>>11)&15;
      const state=cell&512?'ripe':crop===4&&growth===4?'regrow':growth===0?'seed':growth<=2?'sprout':'growing';
      placeImage(ctx,`crop.${crops[crop-1]}.${state}`,x,y);
    }
  }
  for (const it of objects.filter(it=>it.layer==='floor_detail')) placeImage(ctx,objectKey(it,season,night),...it.cell);
  if (!map.indoor && night) {ctx.fillStyle='#10234775';ctx.fillRect(0,0,canvas.width,canvas.height);}
  const queue=objects.filter(it=>it.layer!=='floor_detail').map(it=>({at:it.cell,z:it.layer==='overhang'?0.23:0,image:objectKey(it,season,night)}));
  for (const npc of castOnMap(map)) queue.push({at:npc.at,z:0.3,actor:npc.actor,action:npc.pose||'idle',direction:'south',elapsed:when});
  if (map.id==='coop_in'||map.id==='barn_in') {
    const options=map.id==='coop_in'?[0,1]:[2,3];
    let slot=0;
    for (const a of options) for (let count=0;count<c.items(12,a);count++)
      queue.push({at:[6+2*slot++,5],z:0.2,actor:'creature.'+['chicken','duck','cow','pig'][a],action:'idle',direction:'south',elapsed:when});
  }
  for (let i=0;i<3;i++) {
    const monster=c.monster(i);
    if (!monster) continue;
    const alt=['mudling','reedshade','bubblecrab'][((monster>>11)&3)-1]||'mudling';
    const at=[monster&31,(monster>>5)&31];
    const toward=Math.abs(stat(5)-at[0])>Math.abs(stat(6)-at[1])?facing(Math.sign(stat(5)-at[0]),0):facing(0,Math.sign(stat(6)-at[1]));
    queue.push({at,z:0.35,actor:'creature.'+alt,action:monster&1024?'warning':'idle',direction:toward,elapsed:when,warning:!!(monster&1024)});
  }
  const px=stat(5),py=stat(6), elapsed=when-animation.when;
  const action=elapsed<430?animation.action:'idle';
  queue.push({at:[px,py],z:0.4,actor:actorId(),action,direction:facing(stat(7)-px,stat(8)-py),elapsed:action==='idle'?when:elapsed});
  queue.sort((a,b)=>a.at[1]+a.z-b.at[1]-b.z);
  for (const item of queue) {
    if (item.actor) paintActor(ctx,item.actor,item.at,item.action,item.direction,item.elapsed,item.action==='warning');
    else placeImage(ctx,item.image,...item.at);
    if (item.warning) {ctx.fillStyle='#ffe691'; ctx.font='bold 16px sans-serif'; ctx.fillText('!',item.at[0]*32+14,item.at[1]*32-11);}
  }
  if (!map.indoor && stat(19)) for (let i=0;i<28;i++) {
    const x=(i*71+tick*11)%(canvas.width-20), y=(i*61+tick*25)%(canvas.height-20);
    paintImage(ctx,'prop.rain',x,y,14,14);
  }
  for (const exit of map.exits) paintExit(ctx,exit,map);
  const fx=stat(7),fy=stat(8);
  if (fx>=0 && fy>=0 && fx<w && fy<h) {
    ctx.strokeStyle='#f9ca72';ctx.lineWidth=2;ctx.strokeRect(fx*32+2,fy*32+2,28,28);
  }
}

function paintDialogue(actor, props=[], picture) {
  const header=$('dialog-portrait');
  header.replaceChildren();
  const image=actor?assetElement(actor.replace(/^actor\./,'portrait.'),'portrait'):null;
  if (image) header.append(image);
  const gallery=$('dialog-art');
  gallery.replaceChildren();
  if (picture) {
    const sceneArt=assetElement(picture,'event-picture');
    if (sceneArt) gallery.append(sceneArt);
  }
  if (props.length) {
    const row=document.createElement('div');row.className='prop-row';
    for (const prop of props) {const pic=assetElement(prop,'event-prop');if(pic) row.append(pic);}
    gallery.append(row);
  }
}

function stagedArt(map, point) {
  const event=pixelPack.staging.events.find(item=>item.map===map && item.point===point);
  if (!event) return {};
  const actor=event.actors.find(item=>item.asset)?.asset;
  const still=event.stills?.find(key=>key.endsWith('.'+(stat(23)?'f':'m'))) || event.stills?.find(key=>key.endsWith('.any'));
  return {actor,props:event.props,picture:still};
}
