// Enamel, paper stock and small mechanical fittings of Šeré pleso.
'use strict'
const { newSheet,random,print,line,area,ring,label,mark,grain }=require('./Imprint.cjs')
const green='#174038', blue='#13334a', bone='#f6edce', red='#a23920', coal='#1b2523', rust='#7a4930'
function plate(name,w,h,paper,ink,paint,worn=true) {
  const g=newSheet(w,h,paper)
  const rnd=random(w+h+name.charCodeAt(1))
  const b=h*.033
  if(worn) {
    g.strokeStyle=ink
    g.lineWidth=h*.021
    g.strokeRect(b,b,w-b*2,h-b*2)
  }
  paint(g,w,h,ink)
  if(worn)for(let k=0;k<w*h/545;k++) {
    const x=rnd()*w,y=rnd()*h
    const r=(.3+Math.pow(rnd(),6)*3)*(Math.min(x,y,w-x,h-y)<b*2.7?2.45:.66)
    g.save()
    g.translate(x,y);g.scale(r,Math.max(.4,r*rnd()))
    g.rotate(rnd()*1.25)
    g.globalAlpha=.73
    area(g,[-.65,.4,-.92,-.16,-.51,-.66,.35,-.19,1.52,-.22,.55,.69,-.27,.92],rnd()<.7?rust:'#dad6c8')
    g.restore()
    if(k%8===0) line(g,[x,y,x+.72,y+r*7],rust+'50',.65)
  }
  grain(g,771+w+h,10,worn?26:9)
  print(g,name+'_Plate')
}
plate('Lodge',1024,256,green,bone,(g,w,h,c)=>{
  mark(g,138,130,108,c)
  line(g,[250,31,250,224],c,4)
  label(g,'ŠERÉ PLESO',637,145,'heavy',136,c,'center',700)
  label(g,'ZEMEMERAČSKÁ  STANICA      •      1 514 m',637,207,'sans',40,c)
})
plate('Entry',512,128,bone,red,(g,w,h,c)=>{
  label(g,'VCHOD',200,93,'heavy',88,c)
  line(g,[344,64,455,64],c,16)
  line(g,[414,26,457,64,414,102],c,15)
})
plate('Station',512,128,blue,bone,(g,w,h,c)=>{
  mark(g,72,65,58,c)
  label(g,'MERAČSKÝ  ODDIEL   4',311,88,'sans',61,c,'center',350)
})
for(const [name,title,small,paper,ink] of [
  ['Storage','SKLAD','VÝSTROJ   /   KĽÚČ  2',green,bone],
  ['Archive','ODPISY','DOZORŇA   03',blue,bone],
  ['Power','PRÍVOD','PRÚD  PRE  POHON',red,bone],
  ['Spring','PRAMEŇ','OCHRANNÉ PÁSMO',bone,green],
  ['West','POHON','NÁKLADNÁ LANOVKA',green,bone],
  ['East','VÝSTUP','SEVERNÁ VETVA',blue,bone],
  ['Console','POĽNÁ SIEŤ','MIESTNA  02   ·   DISPEČING  03',bone,coal],
])plate(name,512,256,paper,ink,(g,w,h,c)=>{
  label(g,title,256,145,'heavy',114,c,'center',438)
  line(g,[43,166,469,166],c,3)
  label(g,small,256,221,'sans',46,c,'center',440)
})
plate('Danger',256,256,'#ecba3e',coal,(g,w,h,c)=>{
  line(g,[22,211,128,32,234,211,22,211],c,10)
  area(g,[142,87,122,87,100,147,132,142,120,176,112,166,116,194,144,177,128,179,161,121,125,125],c)
})
plate('Clock',512,512,'#e1ddc2',coal,(g,w,h,c)=>{
  for(let k=0;k<60;k++) {
    const a=k*Math.PI/30,dx=Math.sin(a),dy=-Math.cos(a),r=k%5===0?201:219
    line(g,[256+dx*r,256+dy*r,256+dx*229,256+dy*229],c,k%5===0?7:3)
    if(k%5===0)label(g,String(k/5||12),256+dx*162,273+dy*162,'heavy',49,c)
  }
  label(g,'Š P   7 6',256,207,'sans',22,c)
  ring(g,256,256,11,c,3)
},false)
plate('Ledger',512,640,'#f3e7c2',blue,(g,w,h,c)=>{
  mark(g,69,69,39,red)
  label(g,'VÝKAZ MERANÍ',125,61,'heavy',38,c,'left')
  label(g,'Sklená dolina      /      október 1978',125,92,'body',19,c,'left')
  for(let i=0;i<15;i++)line(g,[36,130+30*i,476,130+30*i],c,1.5)
  for(const x of [36,105,191,258,366,476])line(g,[x,130,x,550],c,1.5)
  for(const [x,s] of [[71,'Dátum'],[144,'Vedúci'],[226,'Bod'],[312,'Smer'],[419,'Kontrola']])
    label(g,s,x,152,'sans',18,c)
  for(let i=0;i<8;i++){
    label(g,String(9+i)+'. 10.',70,183+30*i,'hand',24,c)
    label(g,i%3?'Koreňová':'Žitný',146,183+30*i,'hand',23,c)
    label(g,i%3?'24':'24 a',223,183+30*i,'hand',23,c)
    label(g,i%3?'chýba':'nový',315,183+30*i,'hand',23,i%3?c:red)
  }
  label(g,'Porovnať s poľným náčrtom.',264,603,'hand',36,red)
},false)
plate('Calendar',512,640,'#e6dfc9',red,(g,w,h,c)=>{
  g.fillStyle=c;g.fillRect(0,0,512,148)
  label(g,'1978  /  OKTÓBER',256,107,'heavy',65,bone)
  mark(g,255,324,176,blue)
  for(let i=0;i<31;i++) {
    const x=42+(i%8)*61,y=493+Math.floor(i/8)*40
    label(g,String(i+1),x,y,'sans',30,(i+1)%7===1?red:coal)
    if(i===23)ring(g,x,y-10,23,red,4)
  }
},false)
plate('TimberLine',1024,512,'#e0d9b8',blue,(g,w,h,c)=>{
  for(let i=0;i<=36;i++){
    const x=i*27.5+17
    line(g,[x,80,x,480],c+'5c',1)
  }
  for(let i=0;i<15;i++)line(g,[17,80+28*i,1007,80+28*i],c+'5c',1)
  label(g,'SKLENÁ  DOLINA     /     VÝŠKOVÝ  PROFIL',39,57,'heavy',39,c,'left')
  line(g,[23,417,115,390,168,432,273,350,312,391,388,350,503,357,545,302,592,318,661,285,716,297,815,232,907,134,985,152],c,4)
  line(g,[80,376,702,183,966,96],red,7)
  line(g,[80,376,704,263,966,96],c,4)
  for(const [x,y] of [[80,376],[702,183],[966,96]])ring(g,x,y,12,red,6)
  label(g,'Prečo sú dve?',373,233,'hand',48,red)
},false)
