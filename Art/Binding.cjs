// Two leaves of a linen survey binder. Continuous paper texture, printed
// margins and bent steel hooks are drawn once at source resolution.
'use strict'
const { newSheet,print,line,area,ring,grain,random }=require('./Imprint.cjs')
const width=2048,height=1408,mid=width*.5
const g=newSheet(width,height,'#283d36'),rnd=random(1978)
for(let i=0;i<height;i+=4)line(g,[0,i,width,i+1],'#111f1c96',1.8)
for(let i=0;i<width;i+=5)line(g,[i,0,i+2,height],'#71857655',1.2)
g.setLineDash([12,6]);g.lineWidth=2;g.strokeStyle='#b59468'
g.strokeRect(10,14,width-20,height-28);g.setLineDash([])
for(let k=0;k<8;k++){
  const inset=26+k*2
  g.fillStyle=k===7?'#ece2c6':k%2?'#cec2a6':'#b0a387'
  g.fillRect(inset,inset,width-2*inset,height-2*inset)
}
for(let i=0;i<14000;i++){
  const x=44+rnd()*(width-88),y=44+rnd()*(height-88)
  line(g,[x,y,x+12*rnd()-5,y+5*rnd()-2],i%4?'#79624b0e':'#fffee42e',rnd()*.97)
}
for(const side of [-1,1]){
  const shade=g.createLinearGradient(mid,0,mid+side*104,0)
  for(const [x,c] of [[0,'#1c1c18b1'],[.067,'#3f351c75'],[.31,'#64583b3b'],[.78,'#fffada22'],[1,'#fffae600']])shade.addColorStop(x,c)
  g.fillStyle=shade;g.fillRect(mid,40,104*side,height-80)
  for(const tick of [73,80]){
    line(g,[mid+tick*side,53,mid+tick*side,height-56],'#a2665154',1.3)
  }
}
line(g,[mid,40,mid,height-40],'#3d392f',4)
for(let i=0;i<11;i++){
  const y=114+i*118
  for(const x of [mid-51,mid+51]){
    ring(g,x,y,10,'#b89568',6)
    ring(g,x,y,6,'#221f18',11)
  }
  g.save();g.translate(mid,y)
  const bow=g.createLinearGradient(0,-29,0,9)
  for(const [x,c] of [[0,'#493f32'],[.12,'#8f8271'],[.19,'#fff4d2'],[.32,'#dabb8d'],[.58,'#6f5c46'],[.84,'#413729'],[1,'#1a1711']])bow.addColorStop(x,c)
  g.lineCap='round'
  for(const [lift,ink,w] of [[9,'#29271e57',11],[0,'#403525',11],[-1,bow,8]]){
    g.beginPath();g.moveTo(-51,lift)
    g.bezierCurveTo(-45,-28+lift,43,-28+lift,51,lift)
    g.lineWidth=w;g.strokeStyle=ink;g.stroke()
  }
  g.restore()
}
grain(g,1978,12,10)
print(g,'Binder_Ink')
