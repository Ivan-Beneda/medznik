// Lens edge and its graduated steel retaining ring. The game places the
// actual angular reticle using the live camera projection, not this texture.
'use strict'
const { newSheet,print,line,ring,random,grain }=require('./Imprint.cjs')
const n=1536,mid=n/2,outer=713,window=667
const bg='#101615',black='#070908',copper='#987655',ivory='#ddd3a6'
const g=newSheet(n,n,bg)
function arc(r,a,b,color,width){
  g.lineWidth=width;g.strokeStyle=color
  g.beginPath();g.arc(mid,mid,r,a,b);g.stroke()
}
function shade(r,color,w){ ring(g,mid,mid,r,color,w) }
function ray(r,t){return [mid+r*Math.sin(t),mid-r*Math.cos(t)]}
shade(outer+38,'#19201d',25)
shade(outer+29,black,4)
shade(outer+35,'#0e1110',8)
shade(outer+17,'#262724',19)
shade(outer+9,black,5)
shade(outer+4,'#423f34',3)
shade(outer,'#090d0b',6)
shade(outer-15,'#2c3028',23)
shade(outer-24,'#13120f',1)
shade(outer-31,copper,4)
shade(outer-34,'#1d211c',7)
for(let i=0;i<720;i++){
  const t=i*Math.PI/360
  line(g,[...ray(outer+13,t),...ray(outer+25,t+.002)],i%2?'#0c100f':'#36372e',3)
  if(i%2===0){
    const l=i%20?i%10?6:11:17
    line(g,[...ray(outer-23,t),...ray(outer-23+l,t)],i%20?'#888676':ivory,i%20?1.7:3)
  }
}
shade(window+4,black,9)
for(const [a,b] of [[3.48,4.14],[4.2,4.38],[.41,.84],[1.27,1.79]]){
  arc(outer-29,a,b,'#f3d9a780',2)
  arc(outer+6,a,b,'#f3d9a750',2)
}
grain(g,286,6,0)
const mask=g.createRadialGradient(mid,mid,0,mid,mid,window)
for(const [r,a] of [[0,1],[.62,1],[.85,.927],[.96,.79],[.99,.53],[1,0]])
  mask.addColorStop(r,'rgba(0,0,0,'+a+')')
g.globalCompositeOperation='destination-out'
g.fillStyle=mask;g.beginPath();g.arc(mid,mid,window,0,Math.PI*2);g.fill()
g.globalCompositeOperation='source-over'
const rnd=random(1865)
for(let i=0;i<211;i++){
  const r=window*(.59+rnd()*.392)
  const [x,y]=ray(r,rnd()*Math.PI*2)
  ring(g,x,y,rnd()*3+.45,i%4?'#51371512':'#fffddf18',1+rnd()*2)
}
print(g,'Lens_Ink')
