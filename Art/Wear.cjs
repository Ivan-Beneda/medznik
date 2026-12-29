// Material studies. A hand-loomed runner, seasonally tracked mud and a worn tread.
'use strict'
const { newSheet,print,line,area,ring,label,grain,mark,random }=require('./Imprint.cjs')
const rng=random(2478)
function runner(){
  const g=newSheet(2048,1024,'#604536')
  g.scale(2048/1280,1024/768)
  const border=['#41352a','#5b392a','#773822','#9d572f','#c9a977','#926042',
    '#39413d','#262a26','#263937','#42635b','#698778','#715449']
  // Keep the colour changes in whole threads and the weave visible on the hem.
  for(let i=0;i<320;i++){
    const turn=Math.min(i,319-i)
    const v=(turn+1)*Math.PI*2/53
    const thread=turn<22 ? [7,7,5,4,5,2,2,2,3,2,6,9,10,9,7,7,3,4,4,3,1,1][turn]
      : Math.min(border.length-1,Math.floor(4.3+3.48*Math.sin(v)+2.64*rng()))
    g.fillStyle=border[thread]
    g.fillRect(i*4,0,4,768)
    if(i>22&&i<298){
      g.fillStyle=border[Math.min(11,thread+1)]
      g.fillRect(i*4,84+rng()*290,4,68+rng()*231)
    }
  }
  for(const s of [-1,1]){
    for(const [d,w,c] of [[15,29,1],[32,5,4],[42,8,2],[49,3,4],[54,2,0],[59,4,9]]){
      const y=s===-1?d:768-d
      line(g,[0,y,1280,y],border[c],w)
    }
    const y=s===-1?86:681
    for(let i=0;i<28;i++){
      const x=i*46+17
      area(g,[x-19,y,x,y-19,x+19,y,x,y+19],border[4])
      area(g,[x-11,y,x,y-11,x+11,y,x,y+11],border[2])
    }
  }
  for(let y=1;y<768;y+=2)for(let x=0;x<1280;x+=8){
    const sel=(Math.floor(y/2)%2)*4
    line(g,[x+sel,y,x+sel+3,y],'#ece6d436',.97)
    line(g,[x+4-sel,y,x+7-sel,y],'#25191340',1.22)
  }
  for(let i=0;i<1044;i++) {
    const x=rng()*1280,y=rng()*768
    line(g,[x,y,x+.83,y+1,x+rng()*3,y+1+rng()*5],'#e8c79b33',.66)
  }
  grain(g,347,21,29)
  print(g,'Runner_Plate')
}
function heel(left){
  const g=newSheet(256,512)
  const mud='#382817'
  const s=left?1:-1
  if(!left){g.translate(256,0);g.scale(-1,1)}
  g.save()
  g.globalAlpha=.22
  area(g,[48,75,72,48,114,42,172,49,203,89,201,138,175,256,180,359,
          182,421,164,472,106,481,81,463,67,363,71,274,46,158],mud)
  g.restore()
  // Interrupted rows of the sole are an identifying clue. There is a piece
  // missing from the outer corner of the left heel, at the hut and stake.
  for(let j=0;j<7;j++){
    const y=70+j*34
    const x=127+Math.sin(j*.73)*4
    const w=77-3*Math.abs(j-2.2)**1.72
    for(const i of [-1,1]){
      const a=i*w
      area(g,[x+i*4,y+16,x+a*.81,y,x+a*.794,y+21,
              x+a*.45,y+22,x+i*4,y+37],mud)
      area(g,[x+a*.863,y,x+a*1.12,y+4,x+a*1.06,y+31,x+a*.844,y+27],mud)
    }
  }
  area(g,[57,88,84,48,133,33,178,43,196,74,164,62,132,54,93,61],mud)
  area(g,[75,344,103,333,158,335,182,353,177,386,146,365,85,375],mud)
  area(g,[74,387,118,378,158,381,181,398,173,421,106,407,74,411],mud)
  if(left)area(g,[109,425,151,430,185,428,177,460,157,478,127,478,115,464],mud)
  else area(g,[72,421,126,422,161,429,183,426,175,461,154,478,95,475,71,458],mud)
  g.resetTransform()
  for(let y=18;y<494;y+=5)for(let x=19;x<237;x+=5){
    const f=rng()
    if(f<.21)g.clearRect(x,y,1+rng()*4,1+rng()*4)
    if(f>.87){g.fillStyle='#653e1c61';g.fillRect(x+rng()*4,y+1,1+rng()*3,1+rng()*4)}
  }
  const pixels=g.getImageData(0,0,256,512)
  for(let i=0;i<pixels.data.length;i+=4){
    const n=(rng()-.5)*36
    for(let k=0;k<3;k++)pixels.data[i+k]+=n
    pixels.data[i+3]*=.41+.55*rng()
  }
  g.putImageData(pixels,0,0)
  print(g,(left?'Heel':'Sole')+'_Plate')
}
function entrance(){
  const g=newSheet(2048,1024)
  g.scale(2048/1536,1)
  for(let i=0;i<741;i++){
    const x=1294+rng()*567-rng()*1098,y=469+rng()*248-rng()*397
    g.fillStyle=rng()>.3?'#3e2d1907':'#ceac7e08'
    g.beginPath()
    g.ellipse(x,y,19+rng()*77,19+rng()*47,rng()*.42,0,6.284)
    g.fill()
  }
  for(let i=0;i<1442;i++){
    const x=124+rng()*1341,y=124+rng()*781
    const s=rng()*.29-.15
    line(g,[x,y,x-13,y-13*s,x-21-rng()*39,y-s*(21+rng()*39)],
      i%3?'#29180828':'#f6d2a42b',.42+rng()*1.04)
  }
  for(let i=0;i<1964;i++){
    const x=986+rng()*491-rng()*454,y=414+rng()*311-rng()*147
    g.fillStyle=rng()>.42?'#3423137e':'#45261159'
    g.fillRect(x,y,1+rng()*3,1+rng()*2)
  }
  const data=g.getImageData(0,0,2048,1024)
  for(let y=0;y<1024;y++)for(let x=0;x<2048;x++) {
    data.data[(y*2048+x)*4+3]*=Math.min(1,x/111,y/92,(2047-x)/157,(1023-y)/121)
  }
  g.putImageData(data,0,0)
  print(g,'Scuff_Plate')
}
runner();heel(true);heel(false);entrance()
