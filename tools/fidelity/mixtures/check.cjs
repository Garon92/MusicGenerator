'use strict'
// CHROMIUM=/path/to/chrome node check.cjs build/mix.html [screenshots-folder]
// Requires playwright-core. No server, network, user profile or builds needed.
const {chromium}=require('playwright-core')
const assert=require('node:assert/strict')
const fs=require('node:fs'),path=require('node:path')
const {createHash}=require('node:crypto')
const {pathToFileURL}=require('node:url')
if(!process.argv[2])throw Error('Supply the generated HTML file')
const file=path.resolve(process.argv[2]),url=pathToFileURL(file).href
const shots=process.argv[3]
if(shots)fs.mkdirSync(shots,{recursive:true})
const html=fs.readFileSync(file,'utf8')
const begin='<script type="application/json" id="data">'
const start=html.indexOf(begin),end=html.indexOf('</script>',start)
assert(start>=0&&end>start)
const data=JSON.parse(html.slice(start+begin.length,end))
const ids=new Set()
const fields=(o,names)=>assert.deepEqual(Object.keys(o).sort(),names.split(' ').sort())
fields(data,'pairs version cue duration')
assert.deepEqual(data.pairs.map(p=>p.names),[
  ['Sólový klavír','Pop'],['Techno','Drum & bass'],['EDM','Flamenco'],
  ['Deep house','Punk rock'],['Ambient','Flamenco'],['UK garage','Ragtime']
])
assert.equal(data.duration,20)
assert.equal(data.cue,8)
assert.deepEqual(data.pairs.map(p=>p.seed),data.pairs.map((_,i)=>data.pairs[0].seed+i*7919))
for(const group of data.pairs){
  fields(group,'names seed clips')
  assert(Number.isSafeInteger(group.seed))
  assert.deepEqual(group.clips.map(c=>c.left),[100,75,50,25,0])
  for(const clip of group.clips){
    fields(clip,'audio wave left bpm section')
    assert(['b','d'].includes(clip.section)&&clip.bpm>30&&clip.bpm<250)
    assert.equal(clip.wave.length,200)
    assert(clip.wave.every(n=>Number.isInteger(n)&&n>=0&&n<=100))
    const bytes=Buffer.from(clip.audio,'base64')
    assert.equal(bytes[0],255)
    assert.notEqual(bytes.subarray(-128,-125).toString(),'TAG')
    ids.add(createHash('sha256').update(bytes).digest('hex'))
    delete clip.audio
  }
}
assert.equal(ids.size,30)
const visible=html.slice(0,start)+JSON.stringify(data)+html.slice(end)
for(const leak of ['/Users/','/home/','file://','/.local/','__PAYLOAD__','localStorage','fetch('])
  assert(!visible.includes(leak),leak)

async function check(browser,mobile){
  const page=await browser.newPage({offline:true,serviceWorkers:'block',hasTouch:true,isMobile:mobile,viewport:{width:1200,height:840}})
  page.setDefaultTimeout(9000)
  const errors=[]
  page.on('pageerror',e=>errors.push(String(e)))
  page.on('console',e=>{if(e.type()==='error')errors.push(e.text())})
  await page.route('**/*',route=>{
    const req=route.request()
    if(req.url()===url&&req.isNavigationRequest())return route.continue()
    errors.push(req.url().slice(0,120))
    return route.abort()
  })
  await page.goto(url)
  const ratios=page.locator('#ratios button')
  const go=async()=>{
    await page.locator('#play').tap()
    await page.waitForFunction(()=>!audio.paused&&audio.readyState>=2&&audio.currentTime>.05)
  }
  async function ready(){
    await page.waitForFunction(()=>pending===null&&audio.currentSrc===source&&audio.readyState>=1)
    assert(await page.evaluate(()=>Math.abs(audio.duration-data.duration)<.1&&!audio.error&&audio.src.startsWith('blob:')))
  }
  async function viewport(width){
    await page.setViewportSize({width,height:820})
    assert(await page.evaluate(()=>document.documentElement.scrollWidth<=innerWidth))
    if(shots&&!mobile)await page.screenshot({path:path.join(shots,'mix-'+width+'.png'),fullPage:true})
  }
  await ready()
  assert.equal(await page.locator('#version').textContent(),data.version)
  await viewport(1200)
  await page.locator('#pairs button').nth(1).click()
  await ready()
  assert.equal(await page.locator('#second').textContent(),'Drum & bass')
  await go()
  await page.locator('#cue').click()
  await page.waitForFunction(()=>audio.currentTime>=8&&!audio.seeking)
  await ratios.nth(1).click()
  await ready()
  await page.waitForFunction(()=>!audio.paused&&!audio.seeking&&audio.currentTime>8)
  await page.evaluate(()=>{
    for(const n of [4,2,1,3,0])document.querySelectorAll('#ratios button')[n].click()
  })
  await ready()
  await page.waitForFunction(()=>index===0&&!audio.paused&&!audio.seeking&&audio.currentTime>8)
  const t=await page.evaluate(()=>audio.currentTime)
  assert(t<12)
  await page.locator('#play').tap()
  await ratios.nth(4).tap()
  await ready()
  assert(await page.evaluate(t=>audio.paused&&Math.abs(audio.currentTime-t)<.6,t))
  await page.locator('#seek').focus()
  await page.keyboard.press('End')
  await page.keyboard.press('Home')
  await page.waitForFunction(()=>audio.currentTime<.2&&!audio.seeking)
  await page.locator('#cue').tap()
  await page.waitForFunction(()=>audio.currentTime>=8&&!audio.seeking)
  await viewport(860)
  await viewport(390)
  await viewport(320)
  for(const [p,group] of data.pairs.entries()){
    await page.locator('#mobile').selectOption(String(p))
    for(const [i,clip] of group.clips.entries()){
      await ratios.nth(i).tap()
      await ready()
      assert.deepEqual(await page.locator('.side span').allTextContents(),group.names)
      assert.equal(await page.locator('#left').textContent(),clip.left+' %')
      assert.equal(await page.locator('#right').textContent(),(100-clip.left)+' %')
      assert.equal(await ratios.nth(i).getAttribute('aria-pressed'),'true')
      assert.equal(await page.locator('#ratios [aria-pressed=true]').count(),1)
      assert.equal(await page.locator('#tempo').textContent(),clip.bpm.toLocaleString('cs-CZ')+' BPM')
      assert.equal(await page.locator('#section').textContent(),(clip.section==='d'?'Drop':'Refrén')+' v 0:08')
      assert(await page.evaluate(()=>document.documentElement.scrollWidth<=innerWidth))
      await page.locator('#cue').tap()
      await go()
      await page.waitForFunction(()=>audio.currentTime>8.07&&!audio.seeking&&!audio.paused)
      assert(await page.evaluate(([p,i])=>pair===p&&index===i&&audio.currentSrc===source&&
        !audio.error&&$('problem').hidden&&document.querySelectorAll('audio').length===1,[p,i]))
      await page.locator('#play').tap()
    }
  }
  await page.locator('#loop').tap()
  await page.evaluate(()=>jump(19.8))
  await go()
  await page.waitForFunction(()=>audio.currentTime<2&&!audio.paused)
  await page.locator('#loop').tap()
  await page.evaluate(()=>jump(19.8))
  await page.waitForFunction(()=>audio.ended)
  await go()
  assert(await page.evaluate(()=>audio.currentTime<2))
  await page.locator('#play').tap()
  assert.deepEqual(errors,[])
  await page.close()
  console.log('Offline Chromium',mobile?'(mobile)':'(desktop)','30 clips, playback, cue, loop and 320–1200px layout checks passed')
}
async function run(){
  const browser=await chromium.launch({executablePath:process.env.CHROMIUM,headless:true})
  try{
    await check(browser,false)
    await check(browser,true)
  }finally{await browser.close()}
}
run().catch(e=>{console.error(e);process.exitCode=1})
