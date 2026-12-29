// Taper both axes independently. Outside the upper corners there is no
// backing at all, so the surveyor can read the horizon at every aspect.
'use strict'
const { newSheet,print }=require('./Imprint.cjs')
const g=newSheet(896,384)
const ink=g.createImageData(896,384)
for(let j=0;j<384;j++)for(let i=0;i<896;i++){
  const u=i/896,v=j/384
  const p=4*(i+896*j)
  const value=Math.exp(-5.3*(u**3.8+v**3.28))
  ink.data[p]=ink.data[p+1]=ink.data[p+2]=255
  ink.data[p+3]=Math.round(255*value)
}
g.putImageData(ink,0,0)
print(g,'Corner_Ink')
