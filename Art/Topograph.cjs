// The same 0.5 m triangles as the playable valley. Units are local to the
// fictional game, with the lake datum at zero. This is not a navigation map.
'use strict'
const { newSheet,print,path,fs,line,ring,random,label,area,grain }=require('./Imprint.cjs')
const trails=JSON.parse(fs.readFileSync(0,'utf8').trim())
if(!trails.length||trails.some(([w,p])=>w<=0||p.length<2))throw Error('Trail samples')
const count=1025,mm=5,width=480*mm,height=380*mm,X=width/2,Y=height/2
const terrain=fs.readFileSync(path.join(process.argv[3],'Height.raw'))
const masks=fs.readFileSync(path.join(process.argv[3],'Surface.raw'))
if(terrain.length!==2*count*count||masks.length!==terrain.length)throw Error('Ground dimensions')
const g=newSheet(width,height)
const rnd=random(2407)
function id(x,y){return Math.round(512+x*2)+count*Math.round(512+y*2)}
function heightAt(i){return terrain.readInt16LE(i*2)*.01}
function wet(i){return masks[i*2+1]}
function tint(){
  const raster=g.createImageData(width,height)
  for(let y=0;y<height;y++)for(let x=0;x<width;x++){
    const i=id((x-X)/mm,(y-Y)/mm),q=(y*width+x)*4
    const z=heightAt(i)
    const water=wet(i)
    const slope=(heightAt(i+1)-heightAt(i-1))+(heightAt(i+count)-heightAt(i-count))
    const wash=water?Math.max(-18,z*4):Math.min(11,Math.max(-12,-slope*5))
    const wood=z>6 && z<48 && masks[i*2]<18 && Math.sin(x*.006+y*.017)+Math.cos(x*.022-y*.008)>.35
    const base=water?[152,194,193]:wood?[216,218,180]:[236,224,190]
    for(let k=0;k<3;k++)raster.data[q+k]=base[k]+wash
    raster.data[q+3]=255
  }
  g.putImageData(raster,0,0)
}
function engrave(){
  // March a NW–SE diagonal in every cell. Each crossed triangle gives
  // one straight segment. A level touching a shared vertex is sampled once.
  const segments=new Map()
  function triangle(x0,y0,z0,x1,y1,z1,x2,y2,z2){
    const lo=Math.min(z0,z1,z2),hi=Math.max(z0,z1,z2)
    for(let z=Math.max(0,Math.floor(lo/5)*5+5);z<=hi;z+=5){
      const xy=[]
      function edge(a,b,c,d,e,f){
        if((c<z)===(f<z))return
        const t=(z-c)/(f-c)
        xy.push(a+(d-a)*t,b+(e-b)*t)
      }
      edge(x0,y0,z0,x1,y1,z1)
      edge(x1,y1,z1,x2,y2,z2)
      edge(x2,y2,z2,x0,y0,z0)
      if(xy.length!==4)throw Error('Contour winding')
      if(z===0){
        const i=id((xy[0]-X)/mm,(xy[1]-Y)/mm)
        if(!wet(i)&&!wet(i-1)&&!wet(i+1)&&!wet(i-count)&&!wet(i+count))continue
      }
      if(!segments.has(z))segments.set(z,[])
      segments.get(z).push(xy)
    }
  }
  for(let y=-190;y<190;y+=.5)for(let x=-240;x<240;x+=.5){
    const i=id(x,y),u=x*mm+X,v=y*mm+Y,s=mm*.5
    const a=heightAt(i),b=heightAt(i+1),c=heightAt(i+count),d=heightAt(i+count+1)
    if(Math.floor(Math.min(a,b,c,d)/5)===Math.floor(Math.max(a,b,c,d)/5))continue
    triangle(u,v,a,u+s,v,b,u+s,v+s,d)
    triangle(u,v,a,u+s,v+s,d,u,v+s,c)
  }
  let emitted=0
  for(const [z,strokes] of segments){
    emitted+=strokes.length
    g.strokeStyle=z===0?'#377376':z%20===0?'#976540':'#aa805a'
    g.lineWidth=z===0?3:z%20===0?2.45:1.55
    g.lineCap='round'
    for(let i=0;i<strokes.length;i+=1540){
      g.beginPath()
      for(const [a,b,c,d] of strokes.slice(i,i+1540)){g.moveTo(a,b);g.lineTo(c,d)}
      g.stroke()
    }
  }
  console.log('Contour levels',segments.size,'segments',emitted)
}
function grid(){
  for(let m=-200;m<=220;m+=20){
    const c=m%100?'#14444f31':'#1f525b66',w=m%100?1:1.75
    line(g,[X+m*mm,0,X+m*mm,height],c,w)
    if(Math.abs(m)<190)line(g,[0,Y+m*mm,width,Y+m*mm],c,w)
  }
  for(let n=0;n<20000;n++){
    const x=rnd()*width,y=rnd()*height
    const i=id((x-X)/mm,(y-Y)/mm)
    if(wet(i) && wet(i+4)&&wet(i-4)){
      if(n%7===0)line(g,[x-9,y,x+10,y-.8],'#38636c55',1)
      continue
    }
    const z=heightAt(i)
    if((n%4)||z<6||z>47||masks[i*2]>31||Math.sin(x*.006+y*.017)+Math.cos(x*.022-y*.008)<.39)continue
    line(g,[x-4,y,x,y-7,x+4,y],'#446a4f6e',1.8)
    line(g,[x,y-4,x,y+5],'#446a4f62',1.3)
  }
}
function trailLines(){
  for(const [w,pts] of trails){
    const xy=pts.flatMap(([x,y])=>[X+mm*x,Y+mm*y])
    line(g,xy,'#f8eaca',w*mm+4)
    if(w<.81)g.setLineDash([12,6])
    line(g,xy,'#865230',Math.max(3.2,w*4.6))
    g.setLineDash([])
  }
  function rect(ax,ay,bx,by){
    const a=X+ax*mm,b=Y+ay*mm,c=X+bx*mm,d=Y+by*mm
    area(g,[a,b,c,b,c,d,a,d],'#453d31')
  }
  rect(-137.5,63,-126.5,71);rect(-151,72,-147,76)
  rect(-159.6,-32.8,-156.5,-31);rect(-75.7,125,-70.3,129)
  rect(162,37.3,166,40.5);rect(174.4,-109.4,179.6,-106)
  rect(-36.4,109,-29,114);rect(-92.5,47,-69.8,49)
  rect(-41,114.3,-21,115);rect(-41,117,-21,117.7)
  const span=[X-73*mm,Y+127*mm,X+164*mm,Y+39*mm]
  line(g,span,'#223b3b',2.4)
  g.setLineDash([5,28]);line(g,span,'#223b3b',10);g.setLineDash([])
}
function letters(){
  for(const [x,y,t] of [[-178,-111,20],[-107,-109,20],[-80,-158,40],
        [171,109,40],[-180,89,20],[219,93,60],[-151,26,20],[187,-101,20],
        [-57,-149,25],[81,137,20],[179,-29,15],[-197,124,20],[39,-139,15],[112,7,5]]){
    // Find a labelled contour close to a preferred quiet area.
    let nearest=null,d=19
    for(let i=x-17;i<x+17;i+=.5)for(let j=y-17;j<y+17;j+=.5){
      const k=id(i,j)
      if(Math.abs(heightAt(k)-t)>.075 || masks[2*k]>0)continue
      const error=Math.hypot(i-x,j-y)
      if(error<d){nearest=[i,j];d=error}
    }
    if(!nearest)continue
    const [a,b]=nearest,k=id(a,b)
    const slope=Math.atan2(heightAt(k+1)-heightAt(k-1),heightAt(k-count)-heightAt(k+count))
    g.save();g.translate(X+a*mm,Y+b*mm)
    g.rotate(Math.abs(slope)>Math.PI/2?slope+Math.PI:slope)
    g.fillStyle='#efe1c0';g.fillRect(-18,-12,36,24)
    label(g,String(t),0,8,'mono',22,'#744724')
    g.restore()
  }
  g.save();g.translate(X+12,Y+42);g.rotate(-.16)
  label(g,'Š E R É   P L E S O',0,0,'body',45,'#265561')
  g.restore()
}
function folds(){
  for(const y of [height*.5]){
    const fade=g.createLinearGradient(0,y-23,0,y+23)
    for(const [a,c] of [[0,'#2d1f0000'],[.46,'#2d1f001c'],[.5,'#2d1f0037'],[.52,'#ffffef69'],[1,'#ffffef00']])fade.addColorStop(a,c)
    g.fillStyle=fade;g.fillRect(0,y-23,width,46)
  }
  for(const x of [width*.25,width*.5,width*.75]){
    const fade=g.createLinearGradient(x-28,0,x+28,0)
    for(const [a,c] of [[0,'#2d1f0000'],[.46,'#2d1f001c'],[.5,'#2d1f0037'],[.52,'#ffffef69'],[1,'#ffffef00']])fade.addColorStop(a,c)
    g.fillStyle=fade;g.fillRect(x-28,0,56,height)
  }
}
tint()
grid()
engrave()
trailLines()
letters()
folds()
grain(g,1978,7.5,9)
print(g,'BasinMap_Ink')
