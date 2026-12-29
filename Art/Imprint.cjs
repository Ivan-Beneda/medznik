// Original vector print workshop. No installed system fonts or external artwork.
'use strict'
const fs = require('node:fs')
const path = require('node:path')
const { createCanvas, GlobalFonts } = require('@napi-rs/canvas')

const families = {
  sans:'FiraSansCondensed-Medium.ttf',
  heavy:'FiraSansCondensed-Bold.ttf',
  mono:'FiraMono-Medium.ttf',
  body:'PT_Serif-Web-Regular.ttf',
  strong:'PT_Serif-Web-Bold.ttf',
  hand:'Caveat-Variable.ttf',
}
for (const [family,file] of Object.entries(families)) {
  const name = 'Survey'+family
  if (!GlobalFonts.registerFromPath(path.join(__dirname,'Type',file),name)) throw Error(file)
}
function write(file,buf) {
  fs.mkdirSync(path.dirname(file),{recursive:true})
  if (!fs.existsSync(file)) fs.writeFileSync(file,buf,{flag:'wx'})
  if (!fs.readFileSync(file).equals(buf)) throw Error('Verify existing '+path.basename(file))
}
function newSheet(w,h,paper) {
  const c=createCanvas(w,h)
  const g=c.getContext('2d')
  if (paper) {g.fillStyle=paper;g.fillRect(0,0,w,h)}
  return g
}
function random(seed) {
  let n=seed|0
  return ()=>((n=(Math.imul(n,1664525)+1013904223)|0)>>>0)/4294967296
}
function print(g,name,folder=process.argv[2]) {
  const bytes=g.canvas.toBuffer('image/png')
  write(path.join(folder,name+'.png'),bytes)
  console.log(name,g.canvas.width,g.canvas.height,bytes.length)
}
function line(g,xy,color,width=1,closed=false) {
  g.beginPath()
  g.moveTo(xy[0],xy[1])
  for(let i=2;i<xy.length;i+=2)g.lineTo(xy[i],xy[i+1])
  if(closed)g.closePath()
  g.strokeStyle=color
  g.lineWidth=width
  g.stroke()
}
function area(g,xy,color) {
  g.beginPath()
  g.moveTo(xy[0],xy[1])
  for(let i=2;i<xy.length;i+=2)g.lineTo(xy[i],xy[i+1])
  g.closePath()
  g.fillStyle=color
  g.fill()
}
function ring(g,x,y,r,color,w=1) {
  g.beginPath()
  g.arc(x,y,r,0,Math.PI*2)
  g.strokeStyle=color
  g.lineWidth=w
  g.stroke()
}
function label(g,value,x,y,face,size,color,align='center',limit=4096) {
  g.font=size+'px Survey'+face
  g.fillStyle=color
  g.textAlign=align
  g.textBaseline='alphabetic'
  g.fillText(value,x,y,limit)
}
function mark(g,x,y,r,ink) {
  g.save()
  g.translate(x,y)
  g.scale(r/100,r/100)
  line(g,[-82,61,0,-80,82,61,-82,61],ink,7)
  line(g,[-87,23,-59,13,-39,19,-13,1,1,-18,42,18,59,11,84,21],ink,9)
  line(g,[-28,39,28,39],ink,5)
  line(g,[0,-98,0,-54],ink,5)
  line(g,[-20,-76,20,-76],ink,5)
  g.restore()
}
function grain(g,seed,strength=8,edge=0) {
  const {width:w,height:h}=g.canvas
  const p=g.getImageData(0,0,w,h)
  const a=p.data
  const rnd=random(seed)
  for(let y=0;y<h;y++)for(let x=0;x<w;x++){
    const i=4*(y*w+x)
    const v=(rnd()+rnd()+rnd()-1.5)*strength
    const wear=edge*Math.exp(-Math.min(x,y,h-1-y,w-1-x)*.059)
    a[i]+=v-wear;a[i+1]+=v-wear*1.14;a[i+2]+=v-wear*1.21
  }
  g.putImageData(p,0,0)
}
module.exports={fs,path,families,write,newSheet,random,print,line,area,ring,label,mark,grain}
