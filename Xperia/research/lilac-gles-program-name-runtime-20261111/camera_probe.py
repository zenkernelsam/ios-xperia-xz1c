"""One camera owner: override, AF, two seconds, MJPEG, every fifth JPEG rotated once."""
import datetime,json,os,subprocess,time
from pathlib import Path
from PIL import Image
root=Path(os.environ['TEMP'])/('lilac-camera-program-'+datetime.datetime.now().strftime('%Y%m%d-%H%M%S'))
assert not root.exists();root.mkdir()
base='http://192.168.68.60:4747'
def curl(url,seconds,output=None):
    args=['curl.exe','--silent','--show-error','--max-time',str(seconds)]
    if output:args+=['-o',str(output)]
    r=subprocess.run(args+[base+url],capture_output=True,text=True,timeout=seconds+3)
    return {'url':url,'rc':r.returncode,'stdout':r.stdout,'stderr':r.stderr}
events=[]
events.append(curl('/override',5));time.sleep(1)
if events[-1]['rc']==0:
    events.append(curl('/cam/1/af',5));time.sleep(2)
    if events[-1]['rc']==0:events.append(curl('/video?1280x720',15,root/'out.mjpeg'))
frames=[];count=0
if (root/'out.mjpeg').exists():
    raw=(root/'out.mjpeg').read_bytes();at=0
    while True:
        start=raw.find(b'\xff\xd8',at)
        end=raw.find(b'\xff\xd9',start+2) if start>=0 else -1
        if start<0 or end<0:break
        count+=1;at=end+2
        if count%5==0:
            source=root/f'f{count:04d}.jpg';source.write_bytes(raw[start:end+2])
            out=root/f'f{count:04d}-rot90.jpg'
            with Image.open(source) as img:img.rotate(90,expand=True).save(out)
            frames.append(str(out))
report={'directory':str(root),'events':events,'complete_mjpeg_frames':count,'rotated_every_fifth':frames,'still_fallback_used':False}
(root/'camera-probe.json').write_text(json.dumps(report,indent=2)+'\n',encoding='utf-8')
print(json.dumps(report,indent=2))
