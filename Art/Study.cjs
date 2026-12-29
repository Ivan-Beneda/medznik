// Small ink illustrations drawn on a 300-unit field square. Roughened
// duplicate strokes, sloped hatching and cross-outs imitate copy pencil.
'use strict'
const { newSheet,print,line,ring,area,label,mark,random }=require('./Imprint.cjs')
const g=newSheet(1536,1536)
const ink='#1c4143',blue='#164963',red='#902c1a',ghost='#2e31412c'
const randomValue=random(1707)
function path(p,c=ink,w=2.3){
  line(g,p,c,w)
  line(g,p.map(v=>v+3*randomValue()-1.5),ghost,1.3)
}
function closed(p,c=ink,w=2.3){
  path(p.concat(p.slice(0,2)),c,w)
}
function circle(x,y,r,c=ink,w=2.3){
  ring(g,x,y,r,c,w)
  ring(g,x-1,y+.5,r+1.1,ghost,1)
}
function box(x,y,w,h,c=ink,thick=2.3){closed([x,y,x+w,y,x+w,y+h,x,y+h],c,thick)}
function hats(x,y,w,h,n,slope=7,c=ink){
  for(let i=0;i<n;i++){
    const p=x+w*i/n
    path([p,y,p-slope,y+h],c,1.55)
  }
}
function shadow(x,y,w){
  for(let i=0;i<24;i++){
    const t=i/24
    const d=w*(.4+randomValue()*.6)
    path([x-d*.5+16*t,y+9*t,x+d*.5,y+7*t],ghost,1)
  }
}
function sketch(id,draw){
  g.save()
  g.translate(384*(id%4),384*Math.floor(id/4));g.scale(1.28,1.28)
  draw()
  g.restore()
}
function flag(x,y,tone){
  box(x-41,y-25,82,50,tone,3.8)
  path([x-41,y-24,x,y,x+41,y-24],tone,3)
  path([x-41,y+24,x,y,x+41,y+24],tone,3)
  path([x-45,y,x+46,y],ink,3)
  path([x,y-33,x,y+81],ink,3)
  for(const s of [-1,1])path([x,y+25,x+s*43,y+79],ink,2.4)
}
sketch(0,()=>{
  shadow(143,248,203)
  closed([29,72,228,58,265,80,265,217,72,242,29,212])
  path([28,72,71,100,268,80]);path([70,100,70,242])
  path([30,111,70,140,266,120])
  hats(40,128,26,81,12,2)
  for(const x of [88,211]){box(x,127-(x-88)*.1,27,28);circle(x+14,145-(x-88)*.1,3)}
  path([130,82,130,61,141,52,194,49,206,57,206,77,196,78,194,65,141,68,141,82])
  mark(g,165,185,40,blue)
  for(const x of [79,248])for(const y of [114,219])circle(x,y-(x-79)*.1,3)
})
sketch(1,()=>{
  closed([66,39,256,68,223,262,34,236],ink)
  closed([42,73,230,33,268,228,81,265])
  path([70,115,223,81],red,3)
  for(let i=0;i<8;i++)path([81+i*2,139+13*i,221+i*2,110+13*i],ink,1.3)
  circle(219,201,29,red);mark(g,219,201,21,red)
  label(g,'24',95,100,'strong',31,blue)
  hats(58,126,11,101,5,-21)
})
sketch(2,()=>{
  closed([134,62,162,28,192,36,166,63,176,83,199,90,222,60,228,91,197,122,172,123,95,239,72,253,47,238,49,213,136,97])
  circle(74,228,12);path([88,203,159,111],ink,4)
  closed([61,91,43,59,45,36,67,48,84,86,154,158,138,169])
  closed([133,174,157,150,240,217,235,240,212,251])
  path([165,178,224,225],red,4)
})
sketch(3,()=>{
  flag(157,74,red)
  path([35,257,157,74,263,259],blue,1.7)
  path([47,238,244,238],ink)
  for(const x of [47,244]){circle(x,238,7);circle(x,238,18,ink,1.1)}
  label(g,'A',69,268,'mono',25,ink);label(g,'B',223,268,'mono',25,ink)
  circle(157,74,5);circle(157,74,39,blue,1.3)
})
sketch(4,()=>{
  shadow(146,247,189)
  for(const r of [98,89,80,24,15,7])circle(147,147,r)
  for(let i=0;i<8;i++){
    g.save();g.translate(147,147);g.rotate(i*Math.PI/4)
    path([-8,-23,-5,-80,5,-80,8,-23]);circle(0,-91,3);g.restore()
  }
  path([146,49,264,49],red,3);path([146,246,264,246],red,3)
})
sketch(5,()=>{
  closed([29,95,266,67,277,199,44,233])
  path([50,119,255,93]);path([64,187,209,171]);path([63,197,188,183])
  label(g,'M / 12',116,168,'heavy',39,ink)
  circle(218,161,39,red);circle(218,161,33,red,1.4)
  label(g,'3',219,176,'mono',39,red)
  for(let i=0;i<16;i++)path([65+i*10,215-i,65+i*10,205-i],ink,1)
})
sketch(6,()=>{
  shadow(155,242,173)
  closed([58,107,139,47,229,73,262,149,184,218,101,224])
  for(const r of [76,67,53,48])circle(124,155,r)
  path([88,158,94,137,112,123,127,120],blue,5)
  path([77,94,164,45,214,58,241,88,254,143,249,163,166,217])
  for(let i=0;i<18;i++)path([170+i*2,84+i*5,220+i*2,62+i*5],ink,1.25)
})
sketch(7,()=>{
  for(const r of [102,92,27,17])circle(149,149,r)
  for(let i=0;i<6;i++){
    g.save();g.translate(149,149);g.rotate(i*Math.PI/3)
    path([-9,-25,-7,-91,7,-91,9,-25]);g.restore()
  }
  path([57,65,85,42,130,29,197,36,230,52],red,3);path([201,54,232,54,216,30],red,3)
})
sketch(8,()=>{
  shadow(151,251,154)
  closed([116,76,184,76,184,117,218,156,218,238,211,247,90,247,82,238,82,156,116,117])
  box(111,46,78,30);hats(120,50,62,20,12)
  path([87,171,126,167,155,177,189,168,216,169],blue,3)
  for(let i=0;i<5;i++)path([99,138+i*19,110+i*2,138+i*19],ink,2)
  path([152,183,135,212,139,223,150,230,161,225,166,211,152,183],blue,3)
  path([236,45,223,75,229,83,238,86,248,81,250,73,236,45],blue,2)
})
sketch(9,()=>{
  for(const sign of [-1,1]){
    g.save();g.translate(150,0);g.scale(sign,1)
    closed([9,93,35,62,82,66,122,191,106,223,59,236,16,222,10,190])
    box(25,49,59,27)
    for(const r of [43,35,29])circle(66,192,r)
    path([31,112,89,99]);path([30,125,93,112]);hats(39,81,48,19,15,2)
    g.restore()
  }
  circle(150,133,19);circle(150,133,11)
})
sketch(10,()=>{
  closed([59,248,94,189,87,159,98,118,86,81,126,112,154,118,184,145,234,167,238,184,224,202,178,204,154,195,131,259])
  path([97,130,73,105,47,105,70,133,94,144])
  path([111,110,97,46,83,33,66,40,67,61,72,48,84,48,92,69,100,115],ink,4)
  path([139,114,144,63,134,41,117,40,119,51,127,49,132,66,127,117],ink,3)
  path([98,122,131,140,175,149,211,177],ink,4)
  path([86,143,125,156,153,154,198,177],ink,3)
  circle(139,145,7);circle(139,145,3)
  path([218,179,234,175,231,186,212,186],ink,4)
  path([222,192,198,196,185,194])
  hats(94,166,35,56,17,17);path([143,171,151,186,181,201],ink)
  for(let i=0;i<9;i++)path([92+i,66+i*4,99+i,65+i*4],ink,1)
})
sketch(11,()=>{
  flag(157,66,blue)
  for(let i=0;i<4;i++){
    const n=2+i,y=133+27*i
    for(let k=0;k<n;k++){
      const x=150-(n-1)*21+k*42
      closed([x-21,y+25,x-18,y+3,x+11,y-1,x+26,y+16,x+19,y+26])
      hats(x-9,y+8,11,14,4,6)
    }
  }
  shadow(150,244,218)
})
sketch(12,()=>{
  path([127,76,127,26,169,26,169,76])
  box(68,76,160,154);box(80,90,135,85);box(83,190,130,25)
  box(81,230,18,19);box(196,230,18,19)
  path([105,164,101,146,117,135,129,110,138,130,151,113,158,126,171,143,168,156],red,3)
  path([92,151,161,160],red,4);path([176,162,210,162]);circle(198,132,7)
  hats(95,194,111,19,20,5);hats(131,35,14,38,5,0)
})
sketch(13,()=>{
  for(const s of [-1,1])path([25,100+s*4,263,38+s*4],ink,2)
  circle(115,66,14);circle(193,46,14);path([114,62,136,89,182,89,198,43])
  path([158,88,158,134]);box(76,132,165,104);box(83,141,148,83)
  for(let i=0;i<9;i++)path([85+i*18,140,85+i*18,224])
  path([81,218,231,148]);path([81,148,231,218]);hats(86,238,149,7,23,2)
})
sketch(14,()=>{
  closed([37,63,112,41,179,65,257,43,261,231,184,250,113,229,37,249])
  path([112,42,113,229]);path([179,65,184,250])
  for(let i=0;i<6;i++)path([59+i*6,205,64+i*6,117,105+i*6,94,165+i*6,147,204+i*6,133],ink,1.3)
  path([73,174,217,96,134,217],red,3);circle(217,96,8,red)
})
sketch(15,()=>{
  g.save();g.translate(133,143);g.rotate(.26);g.translate(-133,-143)
  closed([88,146,70,92,76,58,98,39,127,37,152,57,168,99,164,127,154,159,124,165])
  closed([94,180,158,179,157,241,140,255,109,251,92,232,92,214,115,208,99,197],red,3.8)
  for(let i=0;i<4;i++)path([89+i*4,72+i*20,119,85+i*20,151,70+i*20],ink,5)
  hats(125,190,24,46,6,6);g.restore()
  path([213,197,158,211],red,2.4);path([178,197,158,211,183,215],red,2.4)
})
print(g,'Studies_Ink')
