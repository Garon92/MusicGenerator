/** Optional headless test. Requires playwright-core and Python with soundfile.
 *  CHROMIUM=/path/to/chrome PYTHON=python3 node tools/fidelity/panel/web_test.cjs
 */
'use strict'
const {chromium}=require('playwright-core')
const assert=require('node:assert/strict')
const fs=require('node:fs'),path=require('node:path'),os=require('node:os')
const {pathToFileURL}=require('node:url')
const {execFileSync}=require('node:child_process')

function fixture(dir){
  execFileSync(process.env.PYTHON||'python3',['-c',`
import hashlib,json,numpy as np,soundfile as sf
from pathlib import Path
Path('zvuk').mkdir()
rows=[]
for style in Path('groups.txt').read_text().split():
    for group in ('base','candidate','reference'):
        key=hashlib.sha256((style+group).encode()).hexdigest()[:24]
        row=dict(id=key,file='zvuk/'+key+'.mp3',style=style,group=group)
        rows.append(row)
        sf.write(row['file'],np.zeros((48000*2,2)),48000,format='MP3')
Path('clips.json').write_text(json.dumps(rows))`],{cwd:dir})
  execFileSync(process.env.PYTHON||'python3',[path.join(__dirname,'write_page.py'),
    '--clips','clips.json','--out','index.html'],{cwd:dir})
}

async function check(browser,dir){
  const clips=JSON.parse(fs.readFileSync(path.join(dir,'clips.json')))
  const html=fs.readFileSync(path.join(dir,'index.html'),'utf8')
  for(const name of ['"group"','"candidate"','"reference"','"base"'])assert(!html.includes(name))
  const page=await browser.newPage({hasTouch:true})
  const errors=[]
  page.on('pageerror', e=>errors.push(String(e)))
  page.on('request',req=>{if(/^https?:/.test(req.url()))errors.push(req.url())})
  const get=()=>page.evaluate(()=>JSON.parse(localStorage.getItem(localStorage.key(0))))
  const exportRows=async selector=>{
    const download=page.waitForEvent('download')
    await page.locator(selector).click()
    return JSON.parse(fs.readFileSync(await (await download).path()))
  }
  const layout=async label=>{
    for(const width of [320,390,1100]){
      await page.setViewportSize({width,height:820})
      assert(await page.evaluate(()=>document.documentElement.scrollWidth<=innerWidth))
      if(process.env.PANEL_SHOTS)await page.screenshot({
        path:path.join(process.env.PANEL_SHOTS,label+'-'+width+'.png'),fullPage:true})
    }
  }
  await page.goto(pathToFileURL(path.join(dir,'index.html')).href)
  const {listener,order}=await get()
  const study=await page.evaluate(()=>localStorage.key(0).split('.').pop())
  assert.match(study,/^[0-9a-f]{20}$/)
  const snapshots=[]
  async function snapshot(selector){
    const rows=await exportRows(selector)
    assert.deepEqual(rows,guesses.map((guess,i)=>({
      study,listener,position:i+1,id:order[i].id,options:order[i].options,guess,
      ratings:expected[i]?.ratings??null
    })))
    snapshots.push(rows)
  }
  const groups=fs.readFileSync(path.join(dir,'groups.txt'),'utf8').split('\n').map(line=>line.split(' '))
  const seen=new Set(), expected=[], guesses=[]
  assert(await page.locator('#export').isDisabled())
  assert.equal((await get()).order.length,10)
  for(const [first,size] of [[0,8],[8,2]]){
    assert.equal((await get()).phase,'guess')
    for(let n=0;n<size;n++){
      const i=first+n
      const t=(await get()).order[i]
      const answer=clips.find(c=>c.id===t.id).style
      const pool=groups.find(g=>g.includes(answer))
      assert(pool&&!seen.has(pool)&&t.options.every(k=>pool.includes(k)))
      seen.add(pool)
      if(!n)await layout('guess-'+first)
      assert.equal((await get()).draft.heard,false)
      assert.equal(await page.locator('#target').textContent(),'')
      assert.equal(await page.locator('#evaluate').isVisible(),false)
      assert.equal(await page.locator('#number').textContent(),'Ukázka '+(n+1)+' z '+size)
      assert.equal(await page.locator('input[type=radio]').count(),5)
      assert.equal(await page.locator('#steps i.complete').count(),n)
      assert(t.options.includes(answer))
      assert.equal(t.options.length,4)
      assert.equal(new Set(t.options).size,4)
      const guess=n===0?'?':t.options[0]
      guesses.push(guess)
      await page.locator('input[value="'+guess+'"]').click()
      assert(await page.locator('#lock').isDisabled())
      await page.waitForFunction(()=>document.querySelector('audio').duration>0)
      assert((await page.locator('#sound').getAttribute('src')).endsWith(t.id+'.mp3'))
      if(!n){
        await page.evaluate(()=>{let a=document.querySelector('audio');a.currentTime=a.duration-.4})
        await page.waitForFunction(()=>!document.querySelector('audio').seeking)
        await page.locator('#toggle').click()
        await page.waitForFunction(()=>document.querySelector('audio').ended,null,{timeout:3500})
        assert(await page.locator('#lock').isDisabled())
      }
      await page.locator('#toggle').click()
      await page.waitForFunction(()=>!document.querySelector('#lock').disabled,null,{timeout:6500})
      if(n===1){
        await page.reload()
        assert(await page.locator('#lock').isEnabled())
        assert.equal((await get()).draft.guess,guess)
      }
      await page.locator('#lock').click()
      if(!n)await page.reload()
      assert.deepEqual((await get()).locked,guesses.slice(first))
      assert.equal((await get()).rows.length,first)
      if(!n||n+1===size)await snapshot('#export')
      if(n+1<size){
        assert.equal(await page.locator('#target').textContent(),'')
        assert(await page.locator('#identify').isVisible())
      }
    }
    await page.reload()
    assert.equal((await get()).phase,'rate')
    for(let n=0;n<size;n++){
      const i=first+n
      const t=(await get()).order[i]
      assert.equal(await page.locator('#options').isVisible(),false)
      assert.equal(await page.locator('#evaluate').isVisible(),true)
      assert.equal(await page.locator('#number').textContent(),'Ukázka '+(n+1)+' z '+size)
      assert((await page.locator('#sound').getAttribute('src')).endsWith(t.id+'.mp3'))
      assert((await page.locator('#target').textContent()).length>0)
      assert(await page.locator('#commit').isDisabled())
      assert((await get()).draft.ratings.every(x=>x===null))
      if(!n){
        await layout('ratings-'+first)
        await page.locator('#toggle').click()
        await page.waitForFunction(()=>document.querySelector('audio').currentTime>.08)
        await page.locator('#toggle').click()
      }
      const boxes=page.locator('#criteria input[type=text]')
      await page.locator('label[for=score0]').click()
      assert.equal((await get()).draft.ratings[0],null)
      await boxes.nth(0).fill('0')
      await boxes.nth(1).fill('100')
      await page.locator('#score2').focus()
      await page.keyboard.press('ArrowRight')
      assert.deepEqual((await get()).draft.ratings.slice(0,3),[0,100,51])
      if(n===1){
        await page.reload()
        assert.equal(await page.locator('#options').isVisible(),false)
        assert.deepEqual((await get()).draft.ratings.slice(0,3),[0,100,51])
        await snapshot('#export')
      }
      if(n===0){
        await page.setViewportSize({width:390,height:844})
        await page.locator('#score3').tap()
      }else await page.locator('#score3').click()
      for(let j=4;j<6;j++)await boxes.nth(j).fill('50')
      if(!n)for(const s of ['101','-1','1.5','', '00']){
        await boxes.nth(6).fill(s)
        assert(await page.locator('#commit').isDisabled())
      }
      await boxes.nth(6).fill('87')
      assert(await page.locator('#commit').isEnabled())
      await page.locator('#commit').click()
      expected.push({listener,id:t.id,options:t.options,guess:guesses[i],ratings:[0,100,51,50,50,50,87]})
      assert.deepEqual((await get()).rows,expected)
      if(!n)await snapshot('#export')
    }
    assert(await page.locator('#done').isVisible())
    await page.reload()
    assert(await page.locator('#done').isVisible())
    await layout('completed-'+first)
    await snapshot('#download')
    if(first===0){
      assert.equal((await get()).phase,'break')
      await page.locator('#next').click()
    }
  }
  assert.equal((await get()).phase,'done')
  assert.equal(await page.locator('#next').isVisible(),false)
  assert.equal(seen.size,10)
  assert.deepEqual(errors,[])
  // Feed actual browser files to the offline importer, including reverse order,
  // incomplete blocks, and an export while a slider is still being edited.
  snapshots.forEach((rows,i)=>fs.writeFileSync(path.join(dir,'snapshot-'+i+'.json'),JSON.stringify(rows)))
  execFileSync(process.env.PYTHON||'python3',['-c',`
import csv,json,sys
from pathlib import Path
sys.path.insert(0,sys.argv[1])
from evaluate import read_answers,evaluate
from write_page import HERE,study_key
clips=json.loads(Path('clips.json').read_text())
study=study_key(clips)
for clip in clips:
    clip.update(study=study,seed=1,artist='fixture')
with (HERE.parent/'traits.tsv').open(encoding='utf-8-sig') as source:
    labels=list(csv.DictReader(source,delimiter='\t'))
def check(files,n,rated):
    result=evaluate(clips,labels,read_answers(files,trials=10))
    groups=[row[key] for row in result.values() for key in ('base','candidate','reference') if row[key]]
    assert sum(g['n'] for g in groups)==n
    assert sum(g['rated'] for g in groups)==rated
    assert sum(row['status']=='incomplete_ratings' for row in result.values())==n-rated
    return result
files=sorted(Path().glob('snapshot-*.json'),key=lambda f:int(f.stem.split('-')[1]))
check(files[:1],1,0)
check(files[:2],8,0)
check(files[:3],8,1)
assert check(files,10,10)==check(files[::-1],10,10)
`,__dirname],{cwd:dir})
}

async function run(){
  const dir=fs.mkdtempSync(path.join(os.tmpdir(),'fidelity-test-'))
  let browser
  try{
    const pools=fs.readFileSync(path.join(__dirname,'groups.txt'),'utf8').trim().split('\n')
    fs.writeFileSync(path.join(dir,'groups.txt'),pools.slice(0,10).join('\n'))
    fixture(dir)
    browser=await chromium.launch({executablePath:process.env.CHROMIUM,headless:true})
    await check(browser,dir)
    console.log('Offline listening test OK')
  }finally{
    if(browser)await browser.close()
    fs.rmSync(dir,{recursive:true,force:true})
  }
}
run().catch(e=>{console.error(e);process.exitCode=1})
