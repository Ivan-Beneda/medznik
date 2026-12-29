// Marks on moving optical circles and the removable stamps on the boundary pins.
// The serial marks are fictional. All lettering comes from the bundled OFL files.
'use strict'
const { newSheet,print,line,ring,label,mark,grain,random }=require('./Imprint.cjs')
const chalk='#fff2ca', carbon='#201f1e', red='#a02814'
function circle(){
  // Half a revolution per row. The meeting edges run between two whole marks.
  const g=newSheet(4096,256)
  for(let row=0;row<2;row++){
    const y=row*128
    g.fillStyle='#dbc99e'
    g.fillRect(0,y,4096,128)
    line(g,[0,y+6,4096,y+6],carbon,3)
    line(g,[0,y+121,4096,y+121],carbon,3)
    for(let i=0;i<180;i++){
      const n=(355+row*180+i)%360
      const x=4096*(i+.5)/180
      const ink=n%90?carbon:red
      line(g,[x,y+8,x,y+(n%10===0?54:n%5===0?40:27)],ink,n%10===0?5:3)
      if(n%10===0)label(g,String(n),x,y+105,'heavy',55,ink)
    }
  }
  grain(g,913,7,9)
  print(g,'Graduation_Plate')
}
function works(){
  const g=newSheet(768,256,'#172627')
  const aged='#d8d1b3'
  for(const inset of [15,22]){
    g.strokeStyle=aged
    g.lineWidth=inset===15?6:2
    g.strokeRect(inset,inset,768-2*inset,256-2*inset)
  }
  mark(g,138,129,106,aged)
  label(g,'O P T I K A',260,91,'heavy',59,aged,'left')
  line(g,[262,110,684,110],aged,3)
  label(g,'T–7',264,199,'heavy',96,aged,'left')
  label(g,'042  76',476,185,'mono',52,aged,'left')
  grain(g,451,10,14)
  print(g,'Serial_Plate')
}
function pin(name,recent,reverse){
  const g=newSheet(512,512,recent?'#aaaca7':'#aa8051')
  const ink=recent?'#29303a':'#362118'
  const rnd=random(recent?3322:8365)
  for(let i=0;i<1400;i++){
    const x=rnd()*512,y=rnd()*512,r=.4+rnd()*2.9
    ring(g,x,y,r,i%6===0?'#69371555':'#261f151c',r*.8)
  }
  for(const r of [215,222,238])ring(g,256,256,r,ink,r===222?4:2)
  if(reverse){
    label(g,recent?'D I E L Ň A':'M E R A N I E',256,140,'heavy',40,ink)
    label(g,recent?'X. 78':'VI. 54',256,278,'strong',108,ink)
    line(g,[126,302,386,302],ink,4)
    label(g,recent?'M / 12':'K / 07',256,365,'mono',58,ink)
  }else{
    mark(g,256,126,56,ink)
    label(g,'24',256,356,'heavy',237,ink)
    line(g,[190,385,322,385],ink,5)
  }
  for(let k=0;k<110;k++){
    const x=rnd()*512,y=rnd()*512
    line(g,[x,y,x+rnd()*100,y-rnd()*45],k%3?'#3d362322':'#fffad955',rnd()*1.7)
  }
  grain(g,reverse?338:949,22,22)
  print(g,name+'_Plate')
}
circle()
works()
pin('FirstSeal',false,false)
pin('FirstDate',false,true)
pin('LaterSeal',true,false)
pin('LaterDate',true,true)
