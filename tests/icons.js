// Build Inkdisc's 144px launcher resource and encode test frames (Node.js).
const fs=require('fs'), z=require('zlib'), path=require('path')
function u32(n){let b=Buffer.alloc(4);b.writeUInt32BE(n>>>0);return b}
function chunk(name,p){
 let raw=Buffer.concat([Buffer.from(name),p]),v=-1;
 for(let b of raw){v^=b;for(let j=0;j<8;j++) v=(v>>>1)^((v&1)?0xedb88320:0)}
 return Buffer.concat([u32(p.length),raw,u32(~v)])
}
function png(file,w,h,pixel){
 let buf=Buffer.alloc(h*(w*4+1)),pos=0
 for(let y=0;y<h;y++){
  pos++
  for(let x=0;x<w;x++)for(const n of pixel(x,y))buf[pos++]=Math.round(n)
 }
 fs.writeFileSync(file,Buffer.concat([Buffer.from('89504e470d0a1a0a','hex'),chunk('IHDR',Buffer.concat([u32(w),u32(h),Buffer.from([8,6,0,0,0])])),chunk('IDAT',z.deflateSync(buf,{level:9})),chunk('IEND',Buffer.alloc(0))]))
}
function symbol(x,y) {
 const u=x-72, v=y-74, a=Math.abs(u);
 if(u*u+v*v>64*64)return null;
 const green=[18,61,55],paper=[249,233,190],copper=[238,137,101];
 const top=-24+9*Math.pow(1-a/43,2);
 if(u>=19 && u<=28 && v>=-25 && v<-3+Math.abs(u-23.5)*.95)return copper;
 if(a<=43 && v>=top && v<=top+42 && (a<2.6 || a>38 || v<top+5 || v>top+37))return paper;
 return green
}
function aa(x,y){
 let n=0,c=[0,0,0];for(let j=0;j<4;j++)for(let i=0;i<4;i++){
  let rgb=symbol(x+(i+.5)/4,y+(j+.5)/4);
  if(rgb){n++;for(let k=0;k<3;k++)c[k]+=rgb[k]}
 }
 return [...c.map(u=>u/(n||1)),255*n/16]
}
png(path.join(__dirname,'../assets/icon.png'),144,144,aa)
if(process.argv[2]){
 let raw=['sound-zh','filter-zh','filter-en'].map(n=>fs.readFileSync(path.join(__dirname,n+'.raw')))
 png(process.argv[2],1140,380,(x,y)=>{
  let which=Math.floor(x/380);x=x%380-10;y-=10;
  let radius=Math.hypot(x-179.5,y-179.5),alpha=Math.max(0,Math.min(1,180-radius))
  let bg=[229,229,222];if(!alpha)return [...bg,255];
  let idx=(y*360+x)*4;
  return [...bg.map((v,i)=>v*(1-alpha)+raw[which][idx+2-i]*alpha),255]
 })
}
