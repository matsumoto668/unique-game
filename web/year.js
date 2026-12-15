const lockNames = {
  bridge_repaired:'先到農場修好木橋',summer_open:'夏季起開放',sluice_repaired:'先修復舊水門',
  grandma_present:'阿嫲春季在小屋休養',invited_lin:'先和惠真或阿嫲打聲招呼',
  invited_cai:'先釣到魚，或在鎮河找海生',invited_wu:'先和明珠修橋或在林地工作',
  invited_hsu:'先逛種子攤，或找春枝聊天',invited_cheng:'先到 67 或河邊找小滿',
  coop_built:'可在這裡建小禽舍',barn_built:'可在這裡建小畜棚',glasshouse_built:'可在這裡建玻璃棚'
};
const actions = {
  'panel.shipping':t.box,'panel.seed_stall':t.seed,'panel.animal_stall':t.animal,
  'panel.furniture_stall':t.furniture,'panel.notice':t.notice,'panel.store':t.store,
  'panel.clinic':t.clinic,'panel.grandma':t.grandma,'event.grandma_visit':t.grandma,
  'quest.repair_bridge':t.carpenter,'panel.sleep':t.door,'panel.diary':26
};
const pointLabels = {
  'panel.sleep':'床・休息','panel.diary':'桌上的日記','panel.public_works':'公共工程選擇','panel.relics':'展櫃・捐贈','panel.cooking':'農舍廚房',
  'panel.tool_upgrade':'明珠的工具桌','event.ticket_drawer':'抽屜裡的舊車票','event.grandma_spring_visit':'春末・阿嫲來訪',
  'event.grandma_winter':'阿嫲在港邊','event.finish_year':'寫完這一年的日記','quest.clear_sluice':'舊水門・清理淤塞',
  'quest.sluice_mark':'水位記號','quest.sluice_parts':'水門零件','quest.flood_basket':'橋墩下的菜籃','event.autumn_photo_menu':'阿嫲寄來的舊照片',
  'event.grandma_parcel':'季末包裹','festival.spring_swap':'春苗交換日','festival.night_market':'河岸晚市',
  'festival.harvest_banquet':'新月收成宴','festival.winter_lighting':'冬至點燈','event.public_works_material':'交付工程材料',
  'build.coop':'小禽舍預留地','build.barn':'小畜棚預留地','build.glasshouse':'玻璃棚預留地',
  'panel.feed_poultry':'禽舍飼料槽','panel.feed_livestock':'畜棚飼料槽','farm.egg':'收雞蛋和鴨蛋','farm.milk':'收牛奶和松露',
  'fish.creek':'溪釣點','fish.river':'河釣點','fish.deep_pool':'深潭釣點','fish.sea':'碼頭釣點','fish.moon_snapper':'防波堤釣點',
  'npc.fisher':'海生在河邊','npc.visitor':'月台旅人','event.photos':'鎮長的照片牆','event.seed_friendship':'春枝的種子袋',
  'event.zine_photo_river':'小滿的攝影點','event.villa_group_photo':'鎮長前廊的合照','forage.iron_sign':'淤泥裡的鐵牌',
  'forage.moon_dew':'舊水道的月露','forage.tidepool':'潮間帶採集','forage.woodland':'林地採集','forage.stone':'採石點'
};
const projectNames = ['港邊路燈','河岸木棧道','市場雨棚'];
const buildNames = ['小禽舍','小畜棚','玻璃棚','廚房'];
const buildPrices = ['40 木材・20 石料・220 元','65 木材・40 石料・460 元','50 木材・25 石料・6 份採集品・650 元','20 木材・10 石料・280 元'];
const mapEntry = id => pixelPack.maps.find(map=>map.id===id);
let guideSelection = '';

function pointCaption(point) {
  const tile = actions[point.action];
  return pointLabels[point.action] || (tile && targets[tile]?.replace(/^E\s*/,'')) ||
    pixelPack.staging.events.find(event=>event.map===activeMap().id && event.point===point.id)?.name || '附近的互動點';
}

function worldTarget() {
  const hint = c.world_hint(1), map = activeMap();
  if (hint < 0) {
    const exit=map.exits[-hint-1];
    const name=mapEntry(exit.to).name;
    return map.indoor||requires(exit.requires) ? 'E　前往'+name : lockNames[exit.requires]||name;
  }
  if (hint > 0) return 'E　'+pointCaption(map.interactions[hint-1]);
  return '';
}

function tell(title, body, staged={}) {
  mode=29;
  setupDialog(title,body);
  paintDialogue(staged.actor,staged.props,staged.picture);
}

function yearOption(kind, value, refresh) {
  c.world_choice(kind,value);
  if (refresh) refresh();
  $('dialog-note').textContent=label(0);
  render();
}

function buildMenu(item) {
  tell(buildNames[item],`請明珠建造${buildNames[item]}。${buildPrices[item]}。`,{actor:'actor.carpenter',props:['prop.wood','prop.rock','prop.workbench']});
  choice('交付材料並建造',()=>yearOption(0,item));
}

function seasonEntryAllowed(point) {
  return (!point.season || point.season===activeSeason()) && (!point.day || point.day===stat(29));
}

function actorSpeech(npc) {
  const short=npc.actor.split('.')[1];
  if (short==='mayor') {
    tell('方清遠','前廊可以躲雨，公共工程到別墅一樓談。',{actor:npc.actor});
    return;
  }
  const people={doctor:[0,'惠真','閒時來我家走走，診所後頭還有阿嫲以前種的菜。'],fisher:[1,'海生','下回到港邊，來看看我父親的舊照片。'],carpenter:[2,'明珠','等我收好工具，歡迎到我家坐坐。'],seed_vendor:[3,'春枝','阿嫲以前寄的信在我家，想看的時候來找我。'],clerk:[4,'小滿','我在做一本小誌，歡迎拿一張風景回來。']};
  const guest=people[short];
  if (guest) {
    c.world_guest(guest[0]);
    tell(guest[1],guest[2],{actor:npc.actor});
  } else tell(artIndex[npc.actor]?.name||'旅人','今天打算去哪裡逛逛？',{actor:npc.actor});
}

function interactYear() {
  const map=activeMap();
  const hint=c.world_hint(1);
  if (hint<0) {
    const exit=map.exits[-hint-1];
    const entered=c.world_enter(-hint-1);
    if (entered===1) {closePanel();render();return;}
    tell(mapEntry(exit.to).name,lockNames[exit.requires]||'這條路目前暫時封閉。');
    return;
  }
  const player=[stat(5),stat(6)], front=[stat(7),stat(8)];
  const npc=castOnMap(map).find(item=>String(item.at)===String(front));
  const point=hint>0?map.interactions[hint-1]:null;
  if (npc && !point && String(player)!==String(front)) {actorSpeech(npc);return;}
  if (!point) {extraNote='對著地圖上的門、人物或道具按 E。';render();return;}
  const action=point.action;
  const tile=actions[action];
  if (tile) {
    if (action==='event.grandma_visit' && stat(28)!==0) {tell('休養小屋',lockNames.grandma_present);return;}
    if (action==='quest.repair_bridge') c.world_guest(2);
    const allowed=c.world_panel(tile);
    if (allowed) {
      openPanel(allowed);
      if (map.id==='farmhouse_in' && tile===26 && stat(0)>=13) {
        const drawer=map.interactions.findIndex(p=>p.action==='event.ticket_drawer');
        if (drawer>=0) choice('查看桌子抽屜',()=>{c.world_event(drawer);tell('抽屜裡的舊車票',label(0),stagedArt(map.id,'diary_ticket'));});
      }
      if (map.id==='farmhouse_in' && tile===t.door) setMotion('sleep');
    } else tell(pointCaption(point),label(0));
    return;
  }
  if (action.startsWith('build.')) {buildMenu(['build.coop','build.barn','build.glasshouse'].indexOf(action));return;}
  if (action==='panel.cooking') {
    const kitchen=()=>{
      tell('農舍廚房','用農場食材做飯。今天想吃什麼？',{props:['prop.soup','prop.egg_roll','prop.strawberry_milk']});
      if (!requires('kitchen_renovated')) choice('整修廚房',()=>buildMenu(3));
      else ['胡蘿蔔湯','高麗菜蛋捲','草莓牛奶'].forEach((meal,i)=>choice(meal,()=>yearOption(4,i)));
    };
    kitchen();return;
  }
  if (action==='panel.public_works') {
    tell('方清遠・公共工程',`${projectNames.join('、')}都能完工。秋天先到廣場和居民辨認阿嫲寄來的照片。`,{actor:'actor.mayor',props:['prop.map_scroll','prop.photo']});
    projectNames.forEach((project,i)=>choice(`先做${project}`,()=>yearOption(3,i+1)));
    return;
  }
  if (action==='panel.relics') {tell('別墅的小展櫃','把採到的舊物交給鎮長。',{props:['prop.iron_plate','prop.pottery','prop.stone_weight']});choice('捐贈舊物',()=>yearOption(6,0));return;}
  if (action==='panel.tool_upgrade') {
    tell('明珠的工作桌','第一次收成後可用 5 木材、4 石料和 85 元升級工具。',{actor:'actor.carpenter',props:['prop.upgraded_can','prop.old_axe','prop.strong_line']});
    ['澆水壺','斧頭','釣線'].forEach((tool,i)=>choice('升級'+tool,()=>yearOption(5,i)));return;
  }
  if (action.startsWith('panel.feed_')) {
    const livestock=action.endsWith('livestock');
    const first=livestock?2:0;
    tell(livestock?'畜棚・飼料槽':'禽舍・飼料槽',`現有 ${label(4,first)} ${c.items(12,first)}、${label(4,first+1)} ${c.items(12,first+1)}。餵食用一份割下的草，或由明珠代送 10 元飼料。`,{props:['prop.feed','prop.hay']});
    choice('餵食',()=>yearOption(2,livestock?1:0));return;
  }
  if (action==='event.seed_delivery') {if(c.world_panel(t.store))openPanel(t.store);else tell('送貨',label(0));return;}
  if (action==='npc.fisher') c.world_guest(1);
  if (c.world_event(hint-1)) {setMotion('rod');fishing();return;}
  const artInfo=seasonEntryAllowed(point)?stagedArt(map.id,point.id):{};
  tell(pointCaption(point),label(0),artInfo);
  if (action==='event.finish_year' && stat(0)>=106) choice('寫進日記，繼續生活',()=>{save();closePanel();render();});
  afterAction();
}

function routeTo(destination) {
  const area = isYear() ? activeMap() : mapEntry('farm');
  const first = area.indoor ? area.exits[0].to : area.id;
  const queue=[[first]], visited=new Set([first]);
  while (queue.length) {
    const route=queue.shift(), at=route.at(-1);
    if (at===destination) return (area.indoor?['先從室內出口出去']:[]).concat(route.map(id=>mapEntry(id).name.split('、')[0])).join(' → ');
    for (const [one,two] of pixelPack.guide.links) {
      const next=one===at?two:two===at?one:null;
      if (!next || visited.has(next) || !requires(pixelPack.guide.route_requirements[`${one}:${two}`])) continue;
      visited.add(next);queue.push([...route,next]);
    }
  }
  return '目前沒有開放的路。先查看農場木橋或上游舊水門。';
}

function openTownGuide() {
  mode=30;
  setupDialog('新月鎮導覽',isYear()?'選一個地點，查看現在走得到的路。在路牌或門口按 E。':'完成第一週後可以繼續前往全鎮各區。');
  const holder=$('dialog-extra');
  const board=document.createElement('div');board.className='town-guide';
  const graphic=assetElement('map.town_guide','guide-graphic','新月鎮總覽');
  board.append(graphic);
  const [w,h]=pixelPack.guide.size;
  for (const marker of pixelPack.guide.markers) {
    const button=document.createElement('button');button.type='button';button.textContent=marker.number;
    button.title=marker.label;button.setAttribute('aria-label',marker.label);
    button.style.left=`${marker.position_px[0]/w*100}%`;button.style.top=`${marker.position_px[1]/h*100}%`;
    button.onclick=()=>{guideSelection=marker.map;$('guide-note').textContent=`${marker.label}　${routeTo(marker.map)}`;};
    board.append(button);
  }
  const note=document.createElement('p');note.id='guide-note';
  note.textContent=guideSelection?routeTo(guideSelection):'目前位置　'+activeMap().name;
  holder.append(board,note);
  choice('翻看四季風景',openSeasonAlbum);
}

function openSeasonAlbum() {
  mode=30;
  setupDialog('小滿的四季相簿','選擇季節，沿途看看農場、廣場、鎮河與港邊的變化。');
  const show = index=>{
    $('dialog-extra').replaceChildren();
    const gallery=document.createElement('div');gallery.className='season-album';
    for (const area of ['farm','plaza','riverside','harbor']) gallery.append(assetElement(`view.${area}.${seasons[index]}`,'event-picture',`${seasonNames[index]}季 ${mapEntry(area).name}`));
    $('dialog-extra').append(gallery);
  };
  seasonNames.forEach((name,i)=>choice(`${name}季`,()=>show(i)));
  choice('回到鎮圖',openTownGuide);
  show(stat(28));
}

function expandWeek() {
  if (!c.year_begin()) return;
  previousDay=stat(0);
  closePanel(false);screen('play');save();render();$('map').focus();
}
