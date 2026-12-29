// Original cutouts for close conifer sprays and the dry meadow. Generate
// before running the editor press. No external pictures or font resources.
'use strict'
const { createCanvas } = require('@napi-rs/canvas')
const fs = require('node:fs')
const path = require('node:path')
const { createHash } = require('node:crypto')
const folder = process.argv[2]
if (!folder) throw Error('Usage: node BranchCards.cjs <Textures>')
const selected = new Set(process.argv.slice(3))
const edge = 2048, tile = edge / 2
let state = 0
function random() {
  state = (Math.imul(state, 1664525) + 1013904223) >>> 0
  return (state >>> 8) / 16777216
}
const range = (a, b) => a + random() * (b - a)
const choose = a => a[Math.floor(a.length * random())]
const sat = x => Math.max(0, Math.min(1, x))
const point = (p, angle, r) => [p[0] + Math.sin(angle) * r, p[1] - Math.cos(angle) * r]
const mix = (a, b, t) => [a[0] + (b[0] - a[0]) * t, a[1] + (b[1] - a[1]) * t]
const luminance = (c, l) => 'rgb(' + c.map(k => Math.round(Math.max(0, Math.min(255, k * l)))).join(',') + ')'
function stave(g, a, b, base, tip, color) {
  const d = Math.max(.001, Math.hypot(b[0]-a[0], b[1]-a[1]))
  const x = (b[1]-a[1])/d*.5, y = (a[0]-b[0])/d*.5
  g.fillStyle = color
  g.beginPath()
  g.moveTo(a[0]+x*base, a[1]+y*base)
  g.lineTo(b[0]+x*tip, b[1]+y*tip)
  g.lineTo(b[0]-x*tip, b[1]-y*tip)
  g.lineTo(a[0]-x*base, a[1]-y*base)
  g.closePath()
  g.fill()
}
const palettes = {
  Larch: [[166,101,33],[212,130,38],[199,130,57],[225,166,63],[181,114,42],[239,183,97]],
  Spruce: [[43,62,47],[46,68,57],[62,84,66],[74,94,77],[48,70,62],[65,75,47]],
  Dwarf: [[67,85,40],[61,83,56],[84,101,49],[89,103,67],[60,84,58],[71,86,52]]
}
function cone(g, p, a, len, species) {
  const wood = species==='Larch' ? [115,75,40] : [87,53,33]
  const count = species==='Larch' ? 5 : 11
  for (let k=0;k<count;k++) {
    const t=k/count, w=len*(.12 + .12*Math.sin(t*Math.PI))
    const pt=point(p,a,t*len)
    g.save(); g.translate(...pt); g.rotate(a)
    g.fillStyle=luminance(wood,range(.87,1.3)); g.beginPath()
    g.ellipse(0,0,w,len/count*.95,.19,0,Math.PI*2); g.fill()
    g.fillStyle=luminance(wood,1.5); g.beginPath()
    g.ellipse(-w*.54,-len/count*.3,w*.31,len/count*.48,-.17,0,Math.PI*2); g.fill()
    g.restore()
  }
}
function spray(g, start, heading, length, kind, value) {
  const larch = kind==='Larch', dwarf = kind==='Dwarf'
  const end=point(start,heading,length)
  const bark=larch ? [115,75,41] : [92,65,41]
  stave(g,start,end,dwarf ? 12 : 7,1,luminance(bark,value))
  const number=Math.floor(length/(larch ? 18 : dwarf ? 7 : 5))
  for (let j=0;j<number;j++) {
    const t=(j+range(.08,.98))/number
    const base=mix(start,end,t), sign=random()<.5?-1:1
    const span=larch ? 11 : dwarf ? 5 : 3
    const needle=dwarf ? 76 : larch ? 39 : 44
    const amp=.65+.35*Math.sin((t*.91+.03)*Math.PI)
    for (let i=0;i<span;i++) {
      const turn=larch ? range(-1.6,1.6) : (i%2===0?-sign:sign)*range(.13,1.16)
      const direction=heading+turn*(1-.59*t)
      const extent=needle*range(.44,1.25)*amp
      const color=luminance(choose(palettes[kind]),value*range(.68,1.27)*(.78+.36*t))
      stave(g,base,point(base,direction,extent),range(2.4,5.6),.33,color)
    }
  }
  if (random()<(larch?.23:.12)) cone(g,mix(start,end,.71),heading+.5,length*.22,kind)
}
function conifer(g, kind, q) {
  const larch=kind==='Larch', dwarf=kind==='Dwarf'
  const value=[.90,1.14,1.02,1.04][q]
  const bend=range(-.16,.16)
  const trunk=t=>[512+Math.sin(t*5+q)*26*t+260*bend*t*t,995-858*t]
  const n=dwarf?9:larch?15:16
  const gap=larch ? .09 : .04
  for (let pass=0;pass<2;pass++) {
    for (let j=0;j<n;j++) {
      const t=gap+(.90-gap)*(j+pass*.53)/n
      const side=pass ? -1 : 1
      const a=trunk(t)
      const b=side*range(.65,1.20)*(1-.35*t)+bend
      const r=range(.69,1.08)*(1-.72*t)*(dwarf?405:426)
      const mid=point(a,b,r*.64)
      const end=point(mid,b-side*range(.08,.42),r*.45)
      const wood=larch?[105,60,35]:[97,72,48]
      stave(g,a,mid,(dwarf?14:10)*(1-.53*t),5,luminance(wood,value))
      stave(g,mid,end,6,2,luminance(wood,value*1.25))
      const m=dwarf ? 5 : larch ? 6 : 8
      for (let k=0;k<m;k++) {
        const s=(k+range(.12,.87))/m
        const base=s<.64?mix(a,mid,s/.64):mix(mid,end,(s-.64)/.36)
        const heading=b*.91+(k%2?1:-1)*range(.16,.76)+range(-.11,.11)
        const length=range(.20,.52)*r*(.78+.22*s)+26
        const p=point(base,heading,length)
        const reserve=dwarf ? 93 : 52
        if (p[0]<reserve || p[0]>tile-reserve || p[1]<reserve) continue
        spray(g,base,heading,length,kind,value*range(.67,1.18))
      }
      spray(g,mid,b*.72,r*.47,kind,value*1.22)
    }
  }
  for (let k=0;k<22;k++) {
    const t=k/22,u=(k+1)/22
    const wood=larch?[115,65,32]:[91,70,44]
    stave(g,trunk(t),trunk(u),(dwarf?28:18)*(1-.79*t),(dwarf?26:17)*(1-.8*u),luminance(wood,1))
    if (k>2) spray(g,trunk(t),range(-.91,.91),range(54,118)*(1-.42*t),kind,value*range(.87,1.42))
  }
  spray(g,trunk(.89),bend,149,kind,value*1.25)
}
function meadow(g,q) {
  const palette=[[127,96,44],[165,137,82],[158,112,54],[189,157,91],[119,116,60],[175,149,96]]
  const n=96+q*7
  for (let i=0;i<n;i++) {
    const x=range(319,700)
    const lean=range(-.74,.74)
    const length=range(.27,.98)*(1-.39*Math.abs(lean))*792
    const bend=range(.14,.73)*Math.sign(lean)
    const brightness=range(.65,1.18)
    const color=choose(palette)
    const width=range(4.8,14)
    let p=[x,1021],angle=lean*.36
    for (let j=0;j<7;j++) {
      const t=j/7
      angle=lean*.46+bend*t
      const end=point(p,angle,length/7)
      stave(g,p,end,width*(1-.96*t),width*(1-.98*(j+1)/7),luminance(color,brightness*(.48+.85*t)))
      p=end
    }
    if (length>430 && random()<.48) {
      const stem=point(p,angle,range(93,143));stave(g,p,stem,3,1,luminance(color,1.22))
      for (let k=0;k<27;k++) {
        const t=k/27
        const seed=mix(p,stem,t)
        const a=angle+(k%2?-1:1)*range(.17,.61)
        const head=point(seed,a,range(15,35)*(1-.45*t))
        stave(g,seed,head,range(3,8.5),1,luminance(color,range(1.03,1.53)))
      }
    }
  }
}
function extendRGBA(g) {
  // Alpha-edge colour bleed preserves needle colour before mip reduction.
  const pixels=g.getImageData(0,0,edge,edge)
  const rgb=pixels.data
  let mask=new Uint8Array(edge*edge)
  for(let i=0;i<mask.length;i++) mask[i]=rgb[i*4+3]>16?1:0
  for(let pass=0;pass<4;pass++) {
    const out=mask.slice()
    for(let i=edge+1;i<mask.length-edge-1;i++) {
      if(mask[i]) continue
      const k=mask[i-1]?i-1:mask[i+1]?i+1:mask[i-edge]?i-edge:mask[i+edge]?i+edge:0
      if(!k) continue
      rgb[i*4]=rgb[k*4];rgb[i*4+1]=rgb[k*4+1];rgb[i*4+2]=rgb[k*4+2]
      out[i]=1
    }
    mask=out
  }
  let coverage=0
  for(let i=3;i<rgb.length;i+=4) if(rgb[i]>=74) coverage++
  return [rgb,coverage/(edge*edge)]
}
const zlib=require('node:zlib')
function chunk(tag,body) {
  const kind=Buffer.from(tag)
  const result=Buffer.alloc(12+body.length)
  result.writeUInt32BE(body.length,0);kind.copy(result,4);body.copy(result,8)
  result.writeUInt32BE(zlib.crc32(result.subarray(4,8+body.length)),8+body.length)
  return result
}
function encode(rgba) {
  const header=Buffer.alloc(13)
  header.writeUInt32BE(edge,0);header.writeUInt32BE(edge,4);header[8]=8;header[9]=6
  const bytes=Buffer.alloc((4*edge+1)*edge)
  const row=4*edge
  for(let y=0;y<edge;y++) bytes.set(rgba.subarray(row*y,row*(y+1)),y*(row+1)+1)
  return Buffer.concat([Buffer.from([137,80,78,71,13,10,26,10]),chunk('IHDR',header),
    chunk('IDAT',zlib.deflateSync(bytes,{level:7})),chunk('IEND',Buffer.alloc(0))])
}
fs.mkdirSync(folder,{recursive:true})
for (const [kind,seed] of Object.entries({Larch:100381,Spruce:230712,Dwarf:180792,Sedge:72923})) {
  if(selected.size && !selected.has(kind)) continue
  state=seed
  const c=createCanvas(edge,edge),g=c.getContext('2d')
  for(let q=0;q<4;q++) {
    g.save();g.translate(q%2*tile,Math.floor(q/2)*tile)
    g.beginPath();g.rect(7,7,tile-14,tile-14);g.clip()
    if(kind==='Sedge') meadow(g,q)
    else conifer(g,kind,q)
    g.restore()
  }
  const [rgba,density]=extendRGBA(g)
  const image=encode(rgba)
  const file=path.join(folder,kind+'_Twig.png')
  if(!fs.existsSync(file)) fs.writeFileSync(file,image,{flag:'wx'})
  if(!fs.readFileSync(file).equals(image)) throw Error('Verify existing '+path.basename(file))
  console.log(kind,density.toFixed(3),image.length,createHash('sha256').update(image).digest('hex'))
}
