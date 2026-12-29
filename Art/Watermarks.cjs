// Original in-world gauge rings and the field office's small waymark plates.
'use strict'
const { newSheet,print,line,area,ring,label,grain,mark }=require('./Imprint.cjs')
const pine='#174239',blue='#163346',ink='#1b2523',cream='#f2e7c7',rust='#982d1b'
{
  const g=newSheet(512,512,cream)
  const dye=blue
  for(let i=0;i<96;i++){
    const a=2*Math.PI*i/96
    const u=Math.sin(a),v=-Math.cos(a),r=i%4?218:198
    line(g,[256+u*r,256+v*r,256+u*229,256+v*229],i===0?rust:ink,i%4?2:5.5)
    if(i%4===0)label(g,String(i/4),256+u*169,267+v*169,'heavy',35,i?dye:rust)
  }
  ring(g,256,256,125,dye,3)
  ring(g,256,256,236,dye,4)
  mark(g,256,206,51,dye)
  label(g,'PRÍTOK',256,334,'heavy',30,dye)
  grain(g,722,12)
  print(g,'Sluice_Plate')
}
// Bottle scale and a red bracket around the 750 mL field mark.
{
  const g=newSheet(256,2048,cream)
  for(let i=0;i<=40;i++) {
    const y=1974-i*47.5
    if(i===30){g.fillStyle=rust;g.fillRect(6,y-59,244,118)}
    const dye=i===30?cream:ink
    const major=i%4===0
    line(g,[5,y,major?88:i%2?34:58,y],dye,major?7:4)
    if(major||i===30)label(g,String(i*25),168,y+25,'heavy',71,dye,'center',144)
  }
  grain(g,1783,7,9)
  print(g,'Sampler_Plate')
}
for(const [name,title,small,dye] of [
  ['Blind','POZOROVATEĽŇA','SČÍTANIE KAMZÍKOV',pine],
  ['Optic','OPTIKA','NÁHRADNÝ OBJEKTÍV',blue],
  ['Supplies','ZÁSOBY','DODACIE LISTY',rust],
  ['Emergency','NÚDZOVÁ TRASA','LEN NA ZÁSOBOVANIE',rust],
]) {
  const g=newSheet(512,256,dye)
  g.strokeStyle=cream
  g.lineWidth=5
  g.strokeRect(13,13,486,230)
  label(g,title,256,126,'heavy',88,cream,'center',442)
  line(g,[52,149,460,149],cream,4)
  label(g,small,256,209,'sans',46,cream,'center',434)
  grain(g,813,17,18)
  print(g,name+'_Plate')
}
for(const [name,labelText,flag,arrow] of [
  ['TrailA','BOD  A',rust,-1],
  ['TrailB','BOD  B',rust,1],
  ['TrailC','BOD  C',rust,1],
  ['TrailHut','STANICA',pine,1],
  ['TrailMill','NÁHON',blue,-1],
  ['TrailPeak','SEDLO',blue,1],
]) {
  const g=newSheet(512,128,cream)
  const x=arrow>0?404:108
  line(g,[x-52*arrow,65,x+53*arrow,65],flag,16)
  line(g,[x+14*arrow,24,x+59*arrow,65,x+14*arrow,106],flag,17)
  label(g,labelText,arrow>0?191:319,94,'heavy',86,flag,'center',257)
  grain(g,331,21,24)
  print(g,name+'_Plate')
}
