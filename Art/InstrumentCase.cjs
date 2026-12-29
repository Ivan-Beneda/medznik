// Lacquered instrument emblem, shell icon and a loading screen printed
// directly from the game relief. No user fonts, scene captures or photos.
'use strict'
const { newSheet,path,fs,line,ring,grain,label,mark,write,area }=require('./Imprint.cjs')
const out=process.argv[2]
if(!out)throw Error('Use an empty output directory')
const paper='#fff0c8',bronze='#d1a569',ink='#12221f',orange='#ef6334'
function disc(g,r,color){
  g.fillStyle=color
  g.beginPath()
  g.arc(0,0,r,0,Math.PI*2)
  g.fill()
}
function badge(size){
  const g=newSheet(size,size)
  const fine=size>=48, tiny=size<24
  g.scale(size/256,size/256)
  g.translate(128,128)
  const metal=g.createLinearGradient(-57,-122,49,116)
  for(const [t,col] of [[0,'#836241'],[.11,'#ffe9b7'],[.54,'#ce9d5a'],[.9,'#895125'],[1,'#eed5a8']])
    metal.addColorStop(t,col)
  disc(g,126,ink)
  disc(g,121,metal)
  disc(g,112,'#071411')
  disc(g,108,'#234038')
  if(fine){
    ring(g,0,0,119,paper,1)
    ring(g,0,0,108,'#ba8542',1)
    for(let i=0;i<60;i++){
      const a=i/60*Math.PI*2,c=Math.cos(a),s=Math.sin(a)
      const l=i%5?99:94
      line(g,[c*105,s*105,c*l,s*l],i%5?bronze:paper,i%5?1.3:2.5)
    }
  }
  g.translate(0,7)
  const stroke=tiny?22:fine?10:15
  g.lineJoin='bevel'
  line(g,[-74,51,0,-74,74,51,-74,51,-65,36],paper,stroke)
  line(g,[-84,17,-47,5,-27,11,2,-19,40,13,57,8,84,16],paper,stroke)
  if(fine)line(g,[-18,31,18,31],bronze,6)
  g.translate(0,-71)
  disc(g,tiny?21:15,orange)
  if(fine){
    line(g,[0,-17,0,15],paper,4)
    line(g,[-17,0,17,0],paper,4)
  }
  return g
}
function shell(sizes){
  const header=Buffer.alloc(6+16*sizes.length)
  header.writeUInt16LE(1,2)
  header.writeUInt16LE(sizes.length,4)
  const images=[]
  let offset=header.length
  sizes.forEach((s,i)=>{
    const g=badge(s),a=g.getImageData(0,0,s,s).data
    const stride=Math.ceil(s/32)*4
    const xor=s*s*4
    const entry=Buffer.alloc(40+xor+s*stride)
    entry.writeUInt32LE(40,0)
    entry.writeUInt32LE(s,4)
    entry.writeUInt32LE(s*2,8)
    entry.writeUInt16LE(1,12)
    entry.writeUInt16LE(32,14)
    entry.writeUInt32LE(xor,20)
    for(let y=0;y<s;y++)for(let x=0;x<s;x++){
      const src=(x+y*s)*4,dst=40+(x+(s-1-y)*s)*4
      entry[dst]=a[src+2]
      entry[dst+1]=a[src+1]
      entry[dst+2]=a[src]
      entry[dst+3]=a[src+3]
      if(!a[src+3])entry[40+xor+stride*(s-1-y)+(x>>3)]|=128>>(x%8)
    }
    const p=6+16*i
    header[p]=header[p+1]=s%256
    header.writeUInt16LE(1,p+4)
    header.writeUInt16LE(32,p+6)
    header.writeUInt32LE(entry.length,p+8)
    header.writeUInt32LE(offset,p+12)
    images.push(entry)
    offset+=entry.length
  })
  return Buffer.concat([header,...images])
}
function relief(g){
  const data=fs.readFileSync(path.join(__dirname,'..','Content','Survey','Land','Height.raw'))
  if(data.length!==2101250)throw Error('Height data')
  const sample=(x,y)=>.01*data.readInt16LE(2*(512+2*x+(512+2*y)*1025))
  // Cross sections follow the hillside east of the lake. The same sections
  // are seen in-game from the western instrument station. Vertical exaggeration
  // here is for the printed drawing, not for the compass or map.
  for(let x=220;x>=-116;x-=3){
    const t=(220-x)/336
    const profile=[]
    for(let y=-230;y<=230;y++){
      const u=652+y*2.7+t*36
      const v=287+t*173-Math.max(0,sample(x,y))*2.2
      profile.push(u,v)
    }
    const mix=Math.round(t*14)
    area(g,[...profile,1340,550,-30,550],'rgb('+(28-mix)+','+(57-mix)+','+(51-mix)+')')
    line(g,profile,x%15===10||x%15===-5?'#cead744d':'#cead7429',1)
  }
}
function sleeve(){
  const w=960,h=500,g=newSheet(w,h,'#112723')
  relief(g)
  const wash=g.createLinearGradient(177,0,817,0)
  wash.addColorStop(0,'#0a1a18fa')
  wash.addColorStop(1,'#0a1b1900')
  g.fillStyle=wash
  g.fillRect(0,0,w,h)
  for(let k=0;k<8;k++){
    const x=732+[-142,0,142][k%3], y=211+[-142,0,142][Math.floor(k/3)]
    line(g,[x-4,y,x+4,y],'#ece2c390',1)
    line(g,[x,y-4,x,y+4],'#ece2c390',1)
  }
  const x=732,y=211
  for(const r of [110,121])ring(g,x,y,r,'#e7cc9073',1)
  for(let k=0;k<120;k++){
    const a=k*Math.PI/60,c=Math.cos(a),s=Math.sin(a)
    const v=k%10?117:111
    line(g,[x+121*c,y+121*s,x+v*c,y+v*s],'#e7cc9090',1)
  }
  line(g,[x-159,y,x+159,y],paper,1)
  line(g,[x,y-159,x,y+159],paper,1)
  area(g,[x,y-8,x+8,y,x,y+8,x-8,y],orange)
  mark(g,77,77,28,bronze)
  label(g,'SKLENÁ DOLINA',126,74,'heavy',21,paper,'left')
  label(g,'X — XI   /   1978',126,97,'mono',14,bronze,'left')
  line(g,[56,133,510,133],'#856f49',1)
  label(g,'MEDZNÍK',52,285,'heavy',129,paper,'left')
  label(g,'Š E R É    P L E S O',59,344,'mono',18,bronze,'left')
  line(g,[56,411,900,411],'#856f49',1)
  label(g,'ZAMERIAVAM',56,451,'heavy',18,paper,'left')
  label(g,'LOADING',210,451,'mono',15,bronze,'left')
  label(g,'G   /   24',900,451,'mono',15,paper,'right')
  grain(g,197804,9,2)
  return g
}
function bitmap(g){
  const {width:w,height:h}=g.canvas,stride=(w*3+3)&~3
  const out=Buffer.alloc(54+h*stride)
  const data=g.getImageData(0,0,w,h).data
  out.write('BM')
  out.writeUInt32LE(out.length,2)
  out.writeUInt32LE(54,10)
  out.writeUInt32LE(40,14)
  out.writeUInt32LE(w,18)
  out.writeUInt32LE(h,22)
  out.writeUInt16LE(1,26)
  out.writeUInt16LE(24,28)
  out.writeUInt32LE(h*stride,34)
  for(let y=0;y<h;y++)for(let x=0;x<w;x++){
    const src=(x+y*w)*4,dst=54+(h-1-y)*stride+x*3
    for(let k=0;k<3;k++)out[dst+k]=data[src+2-k]
  }
  return out
}
const cover=sleeve()
write(path.join(out,'Build','Windows','Application.ico'),shell([16,24,32,48,64,96,128,256]))
write(path.join(out,'Content','Splash','Splash.bmp'),bitmap(cover))
if(process.argv[3]){
  write(path.join(process.argv[3],'Badge.png'),badge(256).canvas.toBuffer('image/png'))
  write(path.join(process.argv[3],'Sleeve.png'),cover.canvas.toBuffer('image/png'))
}
