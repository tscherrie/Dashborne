"""Build the read-only diagnostics view for the December dashboard."""
from pathlib import Path
import sys
ROOT = Path(__file__).resolve().parent
sys.path.insert(0, str(ROOT.parents[1]/'dashborne'))
from ui_codec import encode, decode

def pos(x,y,w,h):
    return dict(left=x,top=y,width=w,height=h)

def label(i,text,x,y,w,h,size=25,color=0xeaf0f6):
    return dict(id=i,text=text,fontSize=size,alignment=36,colorTab={'color0':color},
                position=pos(x,y,w,h),touchable=False)

def screen():
    root=dict(id=0,caption="DASH diagnostics",position=pos(0,0,1920,480),
              resolution=dict(width=1920,height=480),backgroundColor=0x0c1015,
              visible=True,topmost=False,beepEnable=False,hideTimeout=-1)
    root['textview__title']=label(598100,'DASH diagnostics',100,20,840,64,37)
    root['textview__build']=label(598101,'Dashboard build  10 Dec 2026',1080,24,440,56,23,0xa9b8c6)
    root['textview__hint']=label(598102,'Read-only    /    Refresh to check the latest boot and receiver status',100,388,1150,64,23,0xa9b8c6)
    for i,title in enumerate(('Uptime','Available memory','Extra menu','Extensions started','Widget views','Screen Mirroring')):
        panel=dict(id=118110+i,position=pos(100+(i%3)*578,102+(i//3)*138,560,124),backgroundColor=0x1b222c)
        panel['textview__heading']=label(598110+i,title,24,10,510,40,22,0x86cfff)
        panel['textview__value']=label(598120+i,'Unavailable',24,50,516,56,29)
        root[f'window__tile{i}']=panel
    for i,(text,x,y) in enumerate((('Back',1590,20),('Refresh',1590,387))):
        root[f'button__action{i}']=dict(label(298100+i,text,x,y,226,68,25),
            touchable=True,alignment=37,backgroundColor=0x304051,
            colorTab={'color0':0xffffff,'color1':0x86cfff})
    return root

if __name__=='__main__':
    blob=encode(screen())
    assert decode(blob)==screen()
    (ROOT/'assets').mkdir(exist_ok=True)
    (ROOT/'assets/diagnostics.ftu').write_bytes(blob)
