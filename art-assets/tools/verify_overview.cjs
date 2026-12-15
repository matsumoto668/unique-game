const assert = require("node:assert/strict");
const fs = require("node:fs");
const path = require("node:path");
const {pathToFileURL} = require("node:url");
const {chromium} = require(process.env.NEWMOON_PLAYWRIGHT_MODULE || "playwright");

const root = path.resolve(__dirname, "..");
const directions = [[1,0,"ArrowRight"],[-1,0,"ArrowLeft"],[0,1,"ArrowDown"],[0,-1,"ArrowUp"]];

function route(grid, start, target) {
  const queue = [[...start,[]]], visited = new Set([start.join(",")]);
  for (let i=0;i<queue.length;i++) {
    const [x,y,keys] = queue[i];
    if (x===target[0] && y===target[1]) return keys;
    for (const [dx,dy,key] of directions) {
      const nx=x+dx, ny=y+dy, cell=`${nx},${ny}`;
      if (grid[ny]?.[nx]!==0 || visited.has(cell)) continue;
      visited.add(cell);
      queue.push([nx,ny,[...keys,key]]);
    }
  }
  throw new Error(`No walkable route from ${start} to ${target}`);
}

async function main() {
  const browser = await chromium.launch({
    headless:true,
    ...(process.env.NEWMOON_CHROMIUM_PATH ? {executablePath:process.env.NEWMOON_CHROMIUM_PATH} : {}),
  });
  const page = await browser.newPage();
  const errors = [];
  page.on("pageerror", error=>errors.push(error.message));
  try {
    await page.goto(pathToFileURL(path.join(root,"overview.html")).href);
    await page.waitForFunction(()=>document.querySelector("#features img")?.naturalWidth>0);
    assert.equal(await page.locator("#map option").count(),25);
    assert.equal(await page.locator("#gallery figure").count(),16);
    assert.match(await page.locator("#summary").textContent(),/39.*60.*434.*26/);
    const canvas=page.locator("#world");
    assert.equal(await canvas.getAttribute("data-position"),"15,9");
    await canvas.press("ArrowDown");
    assert.equal(await canvas.getAttribute("data-position"),"15,9");
    assert.match(await page.locator("#status").textContent(),/碰撞/);
    await canvas.press("ArrowRight");
    assert.equal(await canvas.getAttribute("data-position"),"16,9");
    await page.locator('input[data-variant="bridge_repaired"]').check();
    assert.match(await page.locator("#status").textContent(),/待修木橋/);
    await page.locator("#map").selectOption("harbor");
    const harbor=JSON.parse(fs.readFileSync(path.join(root,"pack","maps","harbor.json"),"utf8"));
    const start=(await canvas.getAttribute("data-position")).split(",").map(Number);
    for (const key of route(harbor.collision,start,[13,2])) await canvas.press(key);
    assert.equal(await canvas.getAttribute("data-position"),"13,2");
    await canvas.press("e");
    assert.equal(await canvas.getAttribute("data-map"),"riverside");
    assert.equal(await canvas.getAttribute("data-position"),"10,15");
    await canvas.press("e");
    assert.equal(await canvas.getAttribute("data-map"),"harbor");
    assert.equal(await canvas.getAttribute("data-position"),"13,2");
    await page.locator("#category").selectOption("portraits");
    await page.locator("#filter").fill("小安");
    assert.equal(await page.locator("#gallery figure").count(),2);
    assert.deepEqual(errors,[]);
    process.stdout.write("Browser: gallery, map loading, collision and harbor round trip passed.\n");
  } finally {
    await browser.close();
  }
}

main().catch(error=>{console.error(error);process.exitCode=1;});
