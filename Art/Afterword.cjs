// Four in-world artifacts. Slovak period lettering stays on the props, a
// transcription of each ruling is available in both notebook languages.
'use strict'
const { newSheet, random, print, line, area, ring, label, mark, grain }=require('./Imprint.cjs')
const red='#983822',forest='#25463a',navy='#183550',paper='#f2e7c5',coal='#232521'
const randomInk=random(18403)

function rubbed(g,name,wear){
  const {width:w,height:h}=g.canvas
  for(let i=0;i<420;i++){
    const x=randomInk()*w,y=randomInk()*h
    g.fillStyle=randomInk()>.43?'#69452532':'#f9f4d830'
    g.fillRect(x,y,randomInk()*19+.33,randomInk()**6*4+.26)
  }
  grain(g,5651,15,wear)
  print(g,name+'_Plate')
}

{
  const g=newSheet(1024,352,red)
  g.fillStyle=paper
  g.fillRect(15,15,994,322)
  g.fillStyle=red
  g.fillRect(25,25,974,302)
  line(g,[55,174,229,174],paper,25)
  ring(g,142,174,102,paper,16)
  label(g,'ODSTAVENÉ',608,183,'heavy',154,paper,'center',675)
  label(g,'NOSNÉ  LANO  ZLOŽENÉ',610,264,'mono',43,paper)
  rubbed(g,'Closure',48)
}
{
  const g=newSheet(768,416,'#eddcb6')
  g.strokeStyle=navy
  g.lineWidth=7
  g.strokeRect(21,21,726,374)
  line(g,[47,119,721,119],navy,5)
  line(g,[47,309,721,309],navy,4)
  label(g,'ZÁSOBOVANIE   ·   ŠERÉ   PLESO',384,91,'mono',38,navy)
  label(g,'LIEKY',385,274,'heavy',174,navy)
  label(g,'NÁKLAD     4 / 4       SUCHÝ  SKLAD',384,365,'mono',29,navy)
  for(const x of [115,653]){
    line(g,[x,268,x,159],red,13)
    line(g,[x-32,192,x,160,x+32,192],red,13)
    line(g,[x-36,280,x+36,280],red,10)
  }
  rubbed(g,'Supply',26)
}
{
  const g=newSheet(512,512,paper)
  g.fillStyle=forest
  g.fillRect(14,14,484,484)
  mark(g,255,170,151,paper)
  label(g,'HORNÝ ŤAH',256,389,'heavy',83,paper)
  label(g,'NOVÝ  BOD    K 1',256,460,'mono',38,paper)
  rubbed(g,'SurveyPeg',47)
}
{
  const g=newSheet(704,896,paper)
  for(let y=22;y<887;y+=15)line(g,[12,y,690,y],'#8a69350b',1.8)
  label(g,'MERAČSKÝ   ODDIEL   4',58,83,'mono',24,forest,'left')
  label(g,'24  –  3 / 78',646,83,'mono',25,red,'right')
  line(g,[58,107,646,107],forest,3)
  label(g,'Do skončenia konania',350,192,'strong',55,coal)
  const lines=[
    'Prílohy ostávajú v dozornej.',
    'Pôvodný meračský náčrt aj',
    'povolenie s prepisom budú',
    'žiadané v zimnom konaní.',
    '',
    'Dočasný pohon ostáva výlučne',
    'na prevoz zásob. Bez súhlasu',
    'komisie sa práce neobnovia.'
  ]
  lines.forEach((v,i)=>label(g,v,62,282+i*46,'mono',33,navy,'left',571))
  g.save()
  g.translate(202,730);g.rotate(-.196)
  for(const r of [103,92])ring(g,0,0,r,red,r<100?2:6)
  label(g,'ARCHÍV',0,-32,'mono',27,red)
  label(g,'24',0,29,'strong',71,red)
  label(g,'VÝPIS',0,65,'mono',22,red)
  g.restore()
  label(g,'M. Šoltésová',487,766,'hand',58,navy)
  line(g,[372,791,628,791],navy,1.5)
  rubbed(g,'Inquiry',25)
}
