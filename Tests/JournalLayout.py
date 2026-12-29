"""Check warning copy using the actual baked font advances, before GPU review."""
import json
from pathlib import Path
import re

ROOT=Path(__file__).resolve().parents[1]/'Source/Medznik/Print'
SCREENS=((640,480),(800,600),(1024,576),(1280,720),(1280,960),(1440,810),(1600,900),
         (1920,1080),(2560,1080),(3440,1440),(3840,2160),(720,1280))
def read(name): return (ROOT/name).read_text(encoding='utf-8-sig')
def copy(block): return re.findall(r'TEXT\("([^"]+)"\)',block)
def between(block,a,b): return block.split(a,1)[1].split(b,1)[0]
def check(ok):
    if not ok: raise ValueError('Review the warning layout')

def main():
    warning=between(read('Folio.cpp'),'void FPressroom::StorageWarning()','void FPressroom::Run()')
    headings=copy(between(warning,'const auto Heading=','Word(Strong'))
    body=copy(between(warning,'const auto Detail=','Lines(Body'))
    notes=[t for t in copy(read('Settings.cpp')) if t.startswith(('Zápis na disk','The top-right'))]
    check((len(headings),len(body),len(notes))==(8,14,2))
    index=read('Faces.inc')
    chars=json.loads(between(index,'Alphabet[]=TEXT(',');'))
    atlas=[tuple(map(int,v.split(','))) for v in re.findall(r'\{(\d+,\d+,\d+,\d+,-?\d+,-?\d+,\d+)\}',index)]
    check(len(chars)==161 and len(atlas)==161*6*2)
    for line in copy(warning)+notes: check(set(line)<=set(chars))
    cap=0
    count=0
    for x,y in SCREENS:
        scale=min(x/1180,y/900)
        w,h=x/scale,y/scale
        for factor in (.9,1.,1.1):
            def width(face,size,text):
                k=0 if size*scale<=31 else 1
                mult=size/(30 if not k else 72)/64
                return mult*sum(atlas[(face*2+k)*161+chars.index(c)][6] for c in text)
            for title in headings:
                check(width(4,40*factor,title)<=820)
                count+=1
            for line in body+notes:
                detail=line in body
                limit,leading,room,size=(820,1.19,154,29) if detail else (451,1.14,122,24)
                em=size*factor
                rows=['']
                for word in line.split():
                    check(width(3,em,word)<=limit)
                    run=(rows[-1]+' '+word).lstrip()
                    if width(3,em,run)>limit: rows.append(word)
                    else: rows[-1]=run
                check(em*(1.06+leading*(len(rows)-1))<=room+1)
                if detail: cap=max(cap,len(rows))
                count+=1
            for key,caption,limit in (('E','Ukončiť hru',381),('ESC','Zavrieť hru…',390),
                    ('E','Skúsiť znova',381),('ESC','Quit game…',390),('A','Retry',381),('B','Go back',390)):
                check(width(2,21*factor,key)+12+width(0,23*factor,caption)<=limit)
                count+=1
            for dx,dy,sx,sy in ((620,30,259,55),(51,394,384,73),(477,394,404,73)):
                left,top=w/2-465+dx,h/2-253+dy
                check(left>=0 and top>=0 and left+sx<=w and top+sy<=h)
                count+=1
    print(len(SCREENS),'layout geometries, three text sizes,',count,'bounds, maximum',cap,'body lines')
    print('Analytical layout check only. Inspect the captured 1024 x 576 game separately.')

if __name__=='__main__': main()
