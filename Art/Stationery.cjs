// Original stencil type, field-paper fibres, copy pencils and optical shading.
'use strict'
const { newSheet,print,line,ring,area,label,mark,grain,random }=require('./Imprint.cjs')
const white='#fff', graphite='#292e29', orange='#a03c18'
function masthead(){
  // Seven cuts in a narrow metal stencil with an off-axis acute on Í.
  const g=newSheet(1536,432)
  g.scale(2.8,2.84)
  g.translate(6,31)
  function glyph(dx,outline){
    area(g,outline,white)
    g.translate(dx,0)
  }
  glyph(100,[0,117,0,0,30,0,46,57,62,0,91,0,91,117,68,117,68,49,53,102,39,102,24,49,24,117])
  glyph(73,[0,0,64,0,64,21,26,21,26,47,59,47,59,68,26,68,26,96,65,96,65,117,0,117])
  g.beginPath()
  g.moveTo(0,0); g.lineTo(36,0); g.bezierCurveTo(64,0,74,14,74,42)
  g.lineTo(74,76);g.bezierCurveTo(74,103,63,117,35,117);g.lineTo(0,117);g.closePath()
  g.moveTo(26,21);g.lineTo(26,96);g.lineTo(33,96)
  g.bezierCurveTo(44,96,48,90,48,74)
  g.lineTo(48,43);g.bezierCurveTo(48,27,44,21,33,21);g.closePath()
  g.fillStyle=white;g.fill('evenodd');g.translate(82,0)
  glyph(79,[0,0,71,0,71,18,30,96,71,96,71,117,0,117,0,99,41,21,0,21])
  glyph(88,[0,117,0,0,24,0,54,64,54,0,79,0,79,117,55,117,25,53,25,117])
  area(g,[0,-6,9,-26,36,-26,17,-6],white)
  glyph(36,[0,0,26,0,26,117,0,117])
  glyph(0,[0,0,26,0,26,47,50,0,78,0,48,55,80,117,51,117,31,76,26,85,26,117,0,117])
  g.resetTransform()
  const rnd=random(1024)
  g.globalCompositeOperation='destination-out'
  for(let i=0;i<8100;i++){
    g.fillStyle='rgba(0,0,0,'+(.03+rnd()*.24)+')'
    g.fillRect(rnd()*1536,rnd()*432,.4+rnd()*3,.37+rnd()*1.49)
  }
  print(g,'Medznik_Ink')
}
function vignette(){
  const g=newSheet(1024,64)
  const gradient=g.createLinearGradient(0,0,1024,0)
  for(const [x,a] of [[0,1],[.21,.95],[.42,.819],[.54,.664],[.7,.314],[.89,.058],[1,0]])
    gradient.addColorStop(x,'rgba(255,255,255,'+a+')')
  g.fillStyle=gradient; g.fillRect(0,0,1024,64)
  print(g,'Shade_Ink')
  const h=newSheet(512,256)
  h.translate(256,128); h.scale(2,1)
  const fall=h.createRadialGradient(0,0,0,0,0,126)
  for(const [x,a] of [[0,1],[.41,.94],[.64,.52],[.87,.11],[1,0]])
    fall.addColorStop(x,'rgba(255,255,255,'+a+')')
  h.fillStyle=fall; h.fillRect(-128,-128,256,256)
  print(h,'Halo_Ink')
}

function paper(){
  const g=newSheet(1024,1024,'#eee4c6')
  const rnd=random(998)
  for(let i=0;i<3260;i++){
    const x=rnd()*1024,y=rnd()*1024
    line(g,[x,y,x+(rnd()-.44)*18,y+(rnd()-.5)*9],i%5?'#83603d12':'#fff9e264',rnd()*.91)
  }
  for(let i=0;i<391;i++){
    const x=rnd()*1024,y=rnd()*1024,r=22+rnd()*116
    const stain=g.createRadialGradient(x,y,0,x,y,r)
    stain.addColorStop(0,i%3?'#7b601c08':'#fff7dd20')
    stain.addColorStop(1,i%3?'#7b601c00':'#fff7dd00')
    g.fillStyle=stain;g.fillRect(x-r,y-r,r*2,r*2)
  }
  grain(g,919,13,16)
  print(g,'Fiber_Ink')
}
function rubber(){
  const g=newSheet(384,384)
  ring(g,192,192,172,white,6)
  ring(g,192,192,159,white,2)
  ring(g,192,192,119,white,2)
  mark(g,192,191,117,white)
  for(let i=0;i<72;i++){
    const t=Math.PI*i/36
    line(g,[192+Math.cos(t)*126,192+Math.sin(t)*126,192+Math.cos(t)*(i%3?134:151),192+Math.sin(t)*(i%3?134:151)],white,i%3?2:4)
  }
  const rnd=random(1024)
  g.globalCompositeOperation='destination-out'
  for(let i=0;i<2800;i++){
    g.fillStyle='rgba(0,0,0,'+(.03+rnd()*.59)+')'
    g.fillRect(rnd()*384,rnd()*384,1+rnd()*8,.5+rnd()*2.9)
  }
  print(g,'Badge_Ink')
}
masthead()
vignette()
paper()
rubber()
