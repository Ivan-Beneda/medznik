// Directional guard hair, with a second layer of short crimped underfur.
'use strict'
const { newSheet,print,line,grain,random }=require('./Imprint.cjs')
const g=newSheet(1024,1024,'#a8a39c')
const rng=random(91413)
for(let i=0;i<51091;i++){
  const x=rng()*1024,y=rng()*1024
  const fine=i>28000
  const f=rng()
  const w=(fine?.51:1.04)+rng()*(fine?.52:1.11)
  const l=(fine?17:5)+rng()*(fine?46:17)
  const s=Math.sin((x+y*2)*Math.PI*2/1024)
  const dy=l*(.23*(rng()-.5)+.086*s)
  const c=fine?(f>.72?'#f5e8d591':f>.34?'#8975636b':'#302a2342'):
               (f>.42?'#88786a5f':'#e5e0dc6e')
  for(const tx of x+l>1024?[x,x-1024]:[x])for(const ty of y<10||y>1014?[y,y-1024,y+1024]:[y]){
    line(g,[tx,ty,tx+l*.58,ty+dy*.7+.81*s,tx+l,ty+dy],c,w)
  }
}
grain(g,713,8)
print(g,'Pelage_Plate')
