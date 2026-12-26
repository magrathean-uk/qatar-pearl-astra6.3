#!/usr/bin/env python3
"""Exercise the actual browser product with the same inputs available to players.

npm run build && npm run pack
python web/tests/browser.py --swiftshader     # explicitly test a CPU adapter
Use --only webgpu, --only webgl, --only offline or --only standalone for a subset.
"""
import argparse
import json
from pathlib import Path
import shutil
import subprocess
import time

from PIL import Image, ImageStat

from harness import BUILD, ROOT, chromium


def check_picture(path):
    with Image.open(path) as img:
        assert min(img.size) >= 120, img.size
        thumb = img.convert('RGB').resize((80, 48))
        assert max(ImageStat.Stat(thumb).stddev) > 8, 'Blank frame'
        print('Saved', path.name, img.size, flush=True)


def run(browser, host, mode, output):
    standalone = mode == 'standalone'
    touch = mode == 'webgl'
    offline = mode == 'offline'
    webgpu = mode == 'webgpu'
    viewport = dict(width=740,height=392) if touch else dict(width=880,height=540)
    context = browser.new_context(viewport=viewport, has_touch=touch, accept_downloads=True)
    page = context.new_page()
    page.set_default_timeout(180000)
    keys = page.keyboard
    messages, errors, requests = [], [], []
    page.on('pageerror', lambda e: errors.append(str(e)))
    page.on('console', lambda e: messages.append(e.text[:320]) if e.type in ('error','warning') else None)
    page.on('request', lambda e: requests.append(e.url[:200]) if e.url.startswith('http') else None)
    page.on('response', lambda e: errors.append(f'{e.status} {e.url[:110]}') if e.status>=400 else None)
    def wait(expression):
        page.wait_for_function('document.body.dataset.error || (window.pearl && ('+expression+'))',
                               polling=120)
        reason=page.evaluate('document.body.dataset.error')
        assert not reason, reason
    def stats():
        return page.evaluate('window.pearl')
    def click(op, value=None):
        selector=f'[data-op="{op}"]'
        if value is not None:
            selector+=f'[data-value="{value}"]'
        page.locator(selector+':visible').first.click()
    def picture(name):
        path=output/(mode+'-'+name+'.png')
        page.screenshot(path=path)
        check_picture(path)
    try:
        url = host+('/onefile.html' if standalone else '/')+'?inspect'
        if touch: url+='&renderer=webgl'
        if offline: url+='&offline'
        start=time.monotonic()
        page.goto(url)
        if standalone:
            context.set_offline(True)
        wait('pearl.ready')
        state=stats()
        print(mode,'ready in',round(time.monotonic()-start,1),'seconds',state['device'],
              state['triangles'],'triangles',flush=True)
        assert state['device']==('WebGL 2' if touch else 'WebGPU'), state
        assert state['triangles']>5_300_000 and state['lamps']>6500
        assert page.locator('.place').count()==17
        if offline:
            page.wait_for_function('navigator.serviceWorker.controller !== null', polling=100)
            count=page.evaluate("""async()=>{
              const keys=await caches.keys();
              const cache=await caches.open(keys.find(k=>k.startsWith('pearl-')));
              return (await cache.keys()).length;
            }""")
            assert count>50, count
            context.set_offline(True)
            page.reload()
            wait('pearl.ready')
            print('Offline reload loaded',count,'cached assets',flush=True)
        if standalone:
            assert requests == [url], requests[:3]
        if webgpu or touch:
            picture('title')
            click('next')
            assert 'Qanat' in page.locator('#location').inner_text()
            click('prev')
            click('map')
            page.wait_for_selector('#chart')
            page.locator('[data-zoom="1.6"]').click()
            picture('map')
            keys.press('Escape')
            click('tours')
            assert page.locator('.tour').count()==8
            keys.press('Escape')
        if webgpu or standalone:
            click('explore')
            wait('pearl.exploring && pearl.area==="Entire island" && pearl.frames>=1')
            picture('island')
            keys.press('z')
            assert page.locator('#hud').is_hidden()
            keys.press('Escape')
            click('resume')
            assert page.locator('#hud').is_hidden()
            keys.press('z')
            assert page.locator('#hud').is_visible()
            click('after')
            wait('pearl.area==="Qanat Quartier" && pearl.focus.r<370')
            page.mouse.move(viewport['width']/2,viewport['height']/2)
            page.mouse.wheel(0,-300)
            wait('pearl.focus.r<305')
            keys.press('Space')
            wait('pearl.orbit')
            keys.press('Escape')
            wait('pearl.modal==="pause"')
            click('home')
            wait('!pearl.exploring && !pearl.playing && !pearl.modal')
        click('drive')
        wait('pearl.playing && !pearl.modal && pearl.frames>=1')
        if touch:
            button=page.locator('[data-hold="KeyW"]')
            button.wait_for(state='visible')
            b=button.bounding_box()
            cdp=context.new_cdp_session(page)
            cdp.send('Input.dispatchTouchEvent',{'type':'touchStart','touchPoints':[
                {'x':b['x']+b['width']/2,'y':b['y']+b['height']/2}]})
            wait('pearl.speed>.6')
            cdp.send('Input.dispatchTouchEvent',{'type':'touchEnd','touchPoints':[]})
        else:
            # Simulate a dead end while the desktop toolbar is auto-hidden.
            assert page.evaluate('''() => {
              const button=document.getElementById('turnaround');
              const previous=button.hidden;
              button.hidden=false;
              const style=getComputedStyle(button);
              const available=style.opacity==='1' && style.pointerEvents==='auto';
              button.hidden=previous;
              return available;
            }''')
            keys.down('w')
            wait('pearl.speed>.6')
            keys.up('w')
        wait('pearl.distance>.5 && pearl.frames>1')
        assert not stats()['hits']
        picture('drive')
        if webgpu:
            keys.press('Escape')
            wait('pearl.modal==="pause"')
            page.wait_for_timeout(400)
            then=stats()['seconds']
            page.wait_for_timeout(350)
            assert stats()['seconds']==then, 'Physics continued while paused'
            picture('paused')
            click('resume')
            keys.press('c')
            wait('pearl.camera===1')
            keys.press('u')
            wait('pearl.drone')
            keys.press('u')
            wait('!pearl.drone')
            for key, field in [('n','night'),('b','clear'),('h','haze'),('m','muted')]:
                keys.press(key)
                wait('pearl.'+field)
                keys.press(key)
                wait('!pearl.'+field)
            keys.press('p')
            wait('pearl.pilot')
            keys.press('4')
            wait('pearl.pilot && pearl.x>50')
            keys.down('a')
            wait('!pearl.pilot')
            keys.up('a')
            keys.press('j')
            wait('pearl.pilot && pearl.x<0')
            keys.press('Tab')
            wait('pearl.modal==="map"')
            field=page.locator('#island input[type=search]')
            field.press_sequentially('Marina Drive')
            assert page.locator('.results button').first.inner_text()=='Street 201'
            keys.press('Escape')
            assert page.locator('.results').is_hidden() and stats()['modal']=='map'
            field.fill('شارع ٢٠١')
            field.press('Enter')
            assert page.locator('.selection strong').inner_text()=='Street 201'
            facing=page.locator('.selection small')
            before=facing.inner_text()
            page.locator('[data-flip]').click()
            assert {before.lower(),facing.inner_text().lower()}=={'south','north'}
            picture('map-pin')
            page.locator('[data-go]').click()
            wait('pearl.playing && !pearl.modal && !pearl.pilot')
            wait('Math.hypot(pearl.x+390.45,pearl.z+743.56)<10')
            assert not stats()['muted'], 'Map search triggered a driving shortcut'
            with page.expect_download() as photo:
                keys.press('o')
            image=output/'capture.png'
            photo.value.save_as(image)
            check_picture(image)
            if page.evaluate('!!(globalThis.MediaRecorder && HTMLCanvasElement.prototype.captureStream)'):
                keys.press('y')
                wait('pearl.recording')
                initial=stats()['frames']
                wait(f'pearl.frames>={initial+4}')
                with page.expect_download() as video:
                    keys.press('y')
                dest=output/('capture'+Path(video.value.suggested_filename).suffix)
                video.value.save_as(dest)
                assert dest.stat().st_size>4096, dest.stat().st_size
                if shutil.which('ffprobe'):
                    streams=json.loads(subprocess.check_output(['ffprobe','-v','error','-show_streams','-of','json',str(dest)]))
                    kinds={s['codec_type'] for s in streams['streams']}
                    assert {'video','audio'}<=kinds, kinds
                    print('Decoded',dest.name,'with video and engine sound',flush=True)
            keys.press('Escape')
            click('home')
            wait('!pearl.playing && !pearl.modal')
        elif touch:
            keys.press('n')
            wait('pearl.night')
            initial=stats()['frames']
            wait(f'pearl.frames>{initial+1}')
            picture('night')
        assert all(u.startswith(host+'/') for u in requests)
        failures=[m for m in messages if any(x in m for x in
                  ['Validation Error','validation error','GL_INVALID','shader setup','WebGL error','Failed to load'])]
        assert not errors and not failures, errors+failures
        print('Passed',mode,flush=True)
    except Exception:
        print('Console',messages[-5:],errors[-5:],flush=True)
        if not page.is_closed():
            print('Last state',stats(),flush=True)
            page.screenshot(path=output/('failed-'+mode+'.png'),timeout=15000)
        raise
    finally:
        context.close()


if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--swiftshader',action='store_true')
    parser.add_argument('--executable')
    parser.add_argument('--out',type=Path,default=ROOT/'build/browser-tests')
    modes=['webgpu','webgl','offline','standalone']
    parser.add_argument('--only',choices=modes)
    args=parser.parse_args()
    args.out.mkdir(parents=True,exist_ok=True)
    if args.only in (None,'standalone') and not (BUILD.parent/'The-Pearl.html').is_file():
        raise SystemExit('Run npm run pack before standalone tests')
    with chromium(args.swiftshader,args.executable) as (browser,host):
        for name in ([args.only] if args.only else modes):
            run(browser,host,name,args.out)
