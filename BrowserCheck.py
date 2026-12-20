"""Local integration test. Pass the generated HTML and a scratch directory."""
from playwright.sync_api import sync_playwright
import sys, wave, math, struct, pathlib
html, work = (pathlib.Path(x).resolve() for x in sys.argv[1:3])
rate=48000
with wave.open(str(work/'tone.wav'),'wb') as f:
 f.setparams((1,2,rate,0,'NONE','NONE'))
 for block in range(4):
  f.writeframes(b''.join(struct.pack('<h',int(16000*math.sin(2*math.pi*447*i/rate+.3*math.sin(30*i/rate)))) for i in range(rate)))
with sync_playwright() as pw:
 browser=pw.chromium.launch(channel='chrome',headless=True,args=['--mute-audio'])
 page=browser.new_page(viewport={'width':1060,'height':840})
 errors=[]
 page.on('pageerror',lambda err:errors.append(str(err)))
 page.goto(html.as_uri())
 page.set_default_timeout(8000)
 assert '0.4.2' in page.title()
 assert page.evaluate("""async () => {
   const icon = new Image()
   icon.src = document.querySelector('link[rel=icon]').href
   await icon.decode()
   const rgba = document.querySelector('canvas').getContext('2d').getImageData(8,0,32,26).data
   let amber=0, cyan=0
   for(let i=0;i<rgba.length;i+=4){
     if(rgba[i]>225 && rgba[i+2]<190) amber++
     if(rgba[i+2]>195 && rgba[i+1]>135) cyan++
   }
   return amber>=5 && cyan>30
 }""" )
 page.set_input_files('#file',work/'tone.wav')
 page.wait_for_selector('#play:enabled')
 cv=page.locator('canvas')
 b=cv.bounding_box()
 def click(x,y):
  cv.click(position={'x':x,'y':y})
 def drag(x,y,z):
  page.mouse.move(b['x']+x,b['y']+y)
  page.mouse.down()
  page.mouse.move(b['x']+z,b['y']+y,steps=14)
  page.mouse.up()
 click(271,12)
 assert page.locator('#menu').is_visible()
 page.select_option('#menu',label='Low Double')
 assert page.evaluate('e.currentPreset()===9 && p[28]===1 && p[30]===0')
 click(359,48)
 assert page.evaluate('e.currentPreset()===0')
 click(50,348)
 page.click('#play')
 page.wait_for_timeout(400)

 page.wait_for_function("Number(document.querySelector('#time').value)>.15")
 cv.screenshot(path=work/'auto.png')
 page.click('#play')
 click(500,78)
 drag(163,270,467)
 cv.screenshot(path=work/'graph.png')
 def read():return page.evaluate('Array.from(curve.slice(99,101))')
 assert read()==[7000,7000],read()
 click(360,49)
 assert read()==[0,0]
 click(540,49)
 assert read()==[7000,7000]
 click(105,116)
 drag(213,270,315)
 assert read()==[0,0]
 click(360,49)
 assert read()==[7000,7000]
 with page.expect_download() as download:page.click('#store')
 download.value.save_as(work/'saved.json')
 click(230,115)
 assert read()==[0,0]
 page.set_input_files('#project',work/'saved.json')
 page.wait_for_function('curve[100]===7000')
 page.click('#play')
 page.wait_for_function("Number(document.querySelector('#time').value)>1.1")
 assert abs(page.evaluate('(p[23]*128+(p[24]-.5)*6)')-70)<.2
 page.click('#play')
 with page.expect_download() as download:page.click('#save')
 download.value.save_as(work/'render.wav')
 with wave.open(str(work/'render.wav')) as f:
  r=f.getframerate()
  for start,expected in [(.8,466.16),(2.6,440)]:
   f.setpos(int(start*r))
   pcm=struct.unpack('<%dh'%(r//2),f.readframes(r//2))
   measured=2*sum(a<0<=b for a,b in zip(pcm,pcm[1:]))
   print('Pitch',start,measured)
   assert abs(measured-expected)<4
 click(374,76)
 click(619,74)
 assert page.evaluate('p[28]')==1
 click(572,316)
 cv.screenshot(path=work/'harmony.png')
 with page.expect_download() as download:page.click('#save')
 download.value.save_as(work/'chord.wav')
 with wave.open(str(work/'chord.wav')) as f:
  r=f.getframerate()
  f.setpos(r)
  pcm=struct.unpack('<%dh'%r,f.readframes(r))
  for hz in [440,554.365,659.255]:
   mag=abs(sum(x*complex(math.cos(2*math.pi*hz*i/r),math.sin(2*math.pi*hz*i/r)) for i,x in enumerate(pcm)))/r
   print('Chord',hz,round(mag))
   assert mag>700
 click(619,74)
 page.mouse.move(b['x']+770,b['y']+60)
 page.mouse.down()
 page.mouse.move(b['x']+770,b['y']+15,steps=4)
 page.mouse.up()
 assert page.evaluate('p[26]')==.75
 click(359,48)
 assert page.evaluate('p[26]')==.5
 click(541,48)
 assert page.evaluate('p[26]')==.75
 click(489,314)
 click(657,350)
 for k in 'zcg':page.keyboard.press(k)
 click(657,350)
 assert page.evaluate('p[1]===1&&p[11]===1&&p[15]===1&&p[12]===0')
 page.click('#reset')
 with wave.open(str(work/'melody.wav'),'wb') as f:
  f.setparams((1,2,rate,0,'NONE','NONE'))
  for midi in [60,60,62,64,65,67,69,71,72,72]:
   hz=440*2**((midi-69)/12)
   f.writeframes(b''.join(struct.pack('<h',int(15000*math.sin(2*math.pi*hz*i/rate))) for i in range(rate//3)))
 page.set_input_files('#file',work/'melody.wav')
 page.wait_for_selector('#play:enabled')
 click(112,78)
 assert page.evaluate('Math.round(p[2]*3)')==2
 click(275,78)
 assert page.evaluate('Math.round(p[1]*6)===1&&p[0]===0')
 click(366,352)
 assert page.evaluate('p[1]===1&&p[11]===1&&p[12]===0')
 # A failed replacement must leave the last valid take usable.
 page.set_input_files('#file',{'name':'broken.wav','mimeType':'audio/wav','buffer':b'bad'})
 page.wait_for_function("document.querySelector('#status').textContent.includes('Still loaded')")
 assert page.is_enabled('#play') and page.is_enabled('#save') and page.is_enabled('#openFile')
 assert not errors,errors
 browser.close()
 print('Chrome passed')
