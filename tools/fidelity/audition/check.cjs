'use strict'
const {chromium}=require('playwright-core')
const assert=require('node:assert/strict')
const fs=require('node:fs'),path=require('node:path')
const {pathToFileURL}=require('node:url')

// CHROMIUM=/path/to/chrome node check.cjs comparison.html [screenshots-directory]
// Requires playwright-core. No manifest, app build or other file is served.
const {createHash}=require('node:crypto')
const http=require('node:http')
const {once}=require('node:events')
const os=require('node:os')
if(!process.argv[2])throw Error('Supply the generated HTML file')
const file=path.resolve(process.argv[2])
const shots=process.argv[3] && path.resolve(process.argv[3])
if(shots){
  const relative=path.relative(__dirname,shots)
  assert(relative.startsWith('..'+path.sep)||relative==='..'||path.isAbsolute(relative),
         'Keep screenshots outside the source directory')
  fs.mkdirSync(shots,{recursive:true})
}
const html=fs.readFileSync(file,'utf8')
function verifyPage(){
  const open='<script id="data" type="application/json">'
  const start=html.indexOf(open), end=html.indexOf('</script>', start)
  assert(start>=0&&end>start,'No embedded audition data')
  const payload=JSON.parse(html.slice(start+open.length,end))
  const fields=(row,names)=>assert.deepEqual(Object.keys(row).sort(),names.split(' ').sort())
  fields(payload,'id seed index versions duration cue styles')
  assert.equal(payload.duration,24)
  assert.equal(payload.cue,8)
  assert.equal(payload.seed,975731+7919*payload.index)
  fields(payload.versions,'A B D')
  assert.equal(payload.styles.length,7)
  assert.equal(new Set(payload.styles.map(row=>row.id)).size,7)
  for(const row of payload.styles){
    fields(row,'id name clips')
    assert.deepEqual(row.clips.map(c=>c.version),['A','B','D'])
    for(const clip of row.clips){
      fields(clip,'audio wave sha256 version')
      assert.equal(clip.wave.length,240)
      assert(clip.wave.every(n=>Number.isInteger(n)&&n>=0&&n<=100))
      const raw=Buffer.from(clip.audio,'base64')
      assert.equal(createHash('sha256').update(raw).digest('hex'),clip.sha256)
      assert.equal(raw[0],255) // no ID3v2 metadata preceding the first MP3 frame
      assert.equal(raw.subarray(-128,-125).equals(Buffer.from('TAG')),false)
      delete clip.audio
    }
  }
  const visible=html.slice(0,start)+JSON.stringify(payload)+html.slice(end)
  for(const detail of [os.homedir(),__dirname,'file://','/Users/','/home/','/.local/','__PAYLOAD__'])
    if(detail.length>2)assert(!visible.includes(detail),'Unexpected local path or template placeholder')
  assert(!/<script[^>]+\bsrc\s*=/i.test(visible))
  return payload
}
const source=verifyPage()
async function run(browser,url,local){
  const errors=[]
  async function openPage(){
    const page=await browser.newPage({hasTouch:true,viewport:{width:1180,height:840},
                                      offline:local,serviceWorkers:'block'})
    page.setDefaultTimeout(15000)
    page.on('pageerror', e=>errors.push(String(e)))
    page.on('console',e=>{if(e.type()==='error')errors.push(e.text())})
    await page.route('**/*',route=>{
      const r=route.request()
      if(r.url()===url&&r.isNavigationRequest()&&r.method()==='GET')return route.continue()
      errors.push('Unexpected request: '+r.url().slice(0,100))
      return route.abort()
    })
    return page
  }
  const page=await openPage()
  const capture=async name=>{
    if(shots&&local)await page.screenshot({path:path.join(shots,name+'.png'),fullPage:true})
  }
  const status=()=>page.evaluate(()=>({name:$('name').textContent,t:now(),generation,voices:voices.length,when,vol:voices.map(v=>v.volume.gain.value),state}))
  const stored=()=>page.evaluate(()=>JSON.parse(localStorage.getItem(storageKey)))
  const buttons=page.locator('#choices button')
  const go=async()=>{
    await page.locator('#play').click()
    await page.waitForFunction(()=>voices.length===3&&now()>.1&&context.state==='running')
    const audio=await page.evaluate(()=>buffers.map(b=>[b.duration,b.numberOfChannels,b.getChannelData(0).some(x=>Math.abs(x)>.01)]))
    assert(audio.every(([duration,ch,heard])=>Math.abs(duration-24)<.1&&ch===2&&heard))
  }
  await page.goto(url)
  assert.deepEqual(errors,[])
  assert.equal(await page.evaluate(()=>data.id),source.id)
  assert.equal(await page.locator('#note').inputValue(),'')
  assert.equal(await page.locator('#scores [aria-pressed=true]').count(),0)
  const first=(await stored())
  assert.equal(first.styles.length,7)
  assert.equal(new Set(first.styles.map(g=>g.order)).size,6)
  assert.equal((await buttons.nth(1).locator('b').textContent()),'Ukázka 2')
  for(const width of [1180,820,390,320]){
    await page.setViewportSize({width,height:840})
    assert(await page.evaluate(()=>document.documentElement.scrollWidth<=innerWidth))
    await capture('check-'+width)
  }
  await page.setViewportSize({width:390,height:840})
  await go()
  const start=await status()
  await buttons.nth(2).tap()
  await page.waitForFunction(()=>voices[2].volume.gain.value>.998&&voices[0].volume.gain.value<.002)
  const swapped=await status()
  assert.equal(start.generation,swapped.generation)
  assert.equal(start.when,swapped.when)
  assert(swapped.t>start.t)
  await page.keyboard.press('Space')
  await page.waitForFunction(()=>voices.length===0&&context.state==='suspended')
  await page.keyboard.press('Space')
  await page.waitForFunction(()=>voices.length===3&&context.state==='running')
  await page.locator('#cue').tap()
  assert((await status()).t>=8)
  await page.locator('#loop').tap()
  await page.evaluate(()=>seek(23.87))
  await page.waitForFunction(()=>now()<2&&voices.length===3)
  await page.locator('#loop').tap()
  await page.evaluate(()=>seek(23.8))
  await page.waitForFunction(()=>now()===24&&!voices.length)
  await go()
  await page.locator('#play').tap()
  const stopped=await status()
  assert.equal(stopped.voices,0)
  await page.locator('#scores button').nth(3).tap()
  await page.locator('#note').fill('Suchý virbl, výrazný kopák.')
  await page.reload()
  const restored=(await stored())
  assert.equal(restored.take,2)
  assert.equal(restored.styles[0].order,first.styles[0].order)
  assert.equal(restored.styles[0].ratings[2].score,4)
  assert.equal(restored.styles[0].ratings[2].blind,true)
  assert.equal(await page.locator('#note').inputValue(),restored.styles[0].ratings[2].note)
  await page.locator('#reveal').tap()
  assert.deepEqual(await buttons.locator('b').allTextContents(),[...first.styles[0].order].map(i=>'Verze '+'ABD'[+i]))
  assert.deepEqual(await buttons.locator('small').allTextContents(),[...first.styles[0].order].map(i=>source.versions['ABD'[+i]]))
  await page.locator('#scores button').nth(1).tap()
  assert.equal((await stored()).styles[0].ratings[2].blind,false)
  await page.locator('#next').tap()
  assert.equal((await status()).name,'UK garage')
  assert.equal(await buttons.nth(2).locator('b').textContent(),'Ukázka 3')
  await page.locator('#style').selectOption('2')
  await page.locator('#play').tap()
  await page.locator('#style').selectOption('3')
  await page.waitForTimeout(100)
  assert.equal((await status()).voices,0)
  await page.setViewportSize({width:1180,height:840})
  for(let n=0;n<7;n++){
    await page.locator('#list button').nth(n).click()
    assert.equal((await status()).t,0)
    await go()
    await page.keyboard.press('3')
    await page.waitForFunction(()=>voices[2].volume.gain.value>.998)
    await page.keyboard.press('2')
    await page.waitForFunction(()=>voices[1].volume.gain.value>.998)
    await page.keyboard.press('ArrowRight')
    assert((await status()).t>=3)
    await page.keyboard.press('1')
    await page.waitForFunction(()=>voices[0].volume.gain.value>.998)
    assert.equal((await status()).state.take,0)
    await page.locator('#restart').click()
    assert((await status()).t<1)
    if(n===6){
      await page.locator('#cue').click()
      await page.locator('#reveal').click()
      await capture('check-revealed')
    }
  }
  const download=page.waitForEvent('download')
  await page.locator('#download').click()
  const copy=JSON.parse(fs.readFileSync(await (await download).path(),'utf8'))
  assert.equal(copy.styles.length,7)
  assert.equal(copy.styles[0].ratings[2].note,restored.styles[0].ratings[2].note)
  assert.equal(copy.styles[0].ratings[2].blind,false)
  assert.equal(copy.styles[0].ratings[2].version,'ABD'[+first.styles[0].order[2]])
  const fallback=await openPage()
  await fallback.addInitScript(()=>Object.defineProperty(window,'localStorage',{get(){throw Error('disabled')}}))
  await fallback.goto(url)
  assert.match(await fallback.locator('#saved').textContent(),/Jen v této/)
  await fallback.close()
  assert.deepEqual(errors,[])
  await page.close()
  console.log(local?'File (offline)':'Loopback HTTP', 'OK. Checked 21 embedded stereo clips, switching, pause, sleep, seek, loop, end, touch and keyboard, local storage, export and blocked storage.')
}

;(async()=>{
  console.log('Embedded versions',source.versions,'index',source.index,'id',source.id)
  const browser=await chromium.launch({executablePath:process.env.CHROMIUM,headless:true})
  try{
    await run(browser,pathToFileURL(file).href,true)
    // Only the in-memory page is served, on a private loopback port. A parent
    // path exercises deployment in a subdirectory without exposing the disk.
    let requests=0
    const route='/music/audition/'
    const server=http.createServer((req,res)=>{
      if(req.method!=='GET'||req.url!==route){res.writeHead(404);res.end();return}
      ++requests
      res.writeHead(200,{'Content-Type':'text/html; charset=utf-8','Cache-Control':'no-store'})
      res.end(html)
    })
    server.listen(0,'127.0.0.1')
    await once(server,'listening')
    try{
      await run(browser,'http://127.0.0.1:'+server.address().port+route,false)
      assert.equal(requests,3) // first visit, reload, storage-disabled browser
    }finally{server.close()}
  }finally{await browser.close()}
})().catch(err=>{console.error(err);process.exit(1)})
