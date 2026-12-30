// Run with Node 22+. Deterministically bake an original, seamless engraving mask.
// All brush strokes wrap across the tile. The image is sampled in UE as sRGB.
import { deflateSync, crc32 } from "node:zlib";
import { writeFileSync, mkdirSync } from "node:fs";

const N = 2048, mask = N - 1;
const field = new Float32Array(N*N);
let seed = 29641;
function rand() {
    seed = (Math.imul(1664525, seed) + 1013904223) >>> 0;
    return seed / 4294967296;
}
const smooth = x => x*x*(3-2*x);
const mix = (x,y,w) => x+(y-x)*w;
const clamp = t => Math.min(1,Math.max(0,t));

// Broad variation in tooth, with a finer irregularity to break up every band.
for (const [size, amplitude] of [[256,8],[128,6],[64,7],[32,5],[16,5],[8,4],[4,3],[2,3]]) {
    const n=N/size;
    const grid=Float32Array.from({length:n*n},()=>rand()*2-1);
    for(let y=0;y<N;y++){
        const j=Math.floor(y/size), k=(j+1)%n, w=smooth(y/size-j);
        for(let x=0;x<N;x++){
            const a=Math.floor(x/size), b=(a+1)%n, v=smooth(x/size-a);
            const lo=mix(grid[j*n+a],grid[j*n+b],v), hi=mix(grid[k*n+a],grid[k*n+b],v);
            field[x+y*N]+=amplitude*mix(lo,hi,w);
        }
    }
}

// Tapered grooves with a thin upper ridge. Small clustered strokes and glints
// read at different mip levels without a screen-space grit overlay.
function cut(x,y,angle,length,radius,ink) {
    const u=Math.cos(angle), v=Math.sin(angle);
    const r=Math.ceil(radius+1.4);
    for(let step=0;step<length;step++){
        const t=step/length, fade=4*t*(1-t);
        const cx=x+u*step, cy=y+v*step+.65*Math.sin(5*t);
        for(let j=-r;j<=r;j++){
            const px=Math.round(cx+v*j), py=Math.round(cy-u*j);
            const weight=clamp(radius*fade+.55-Math.abs(j));
            const lip=clamp(1-Math.abs(j-radius*fade-1));
            field[(px&mask)+(py&mask)*N]+=ink*fade*(lip*.5-weight);
        }
    }
}
for(let i=0;i<810;i++) {
    const x=N*rand(), y=N*rand(), angle=rand()<.69?-.7+rand()*.32:.85+rand()*.25;
    const gap=5+rand()*10;
    const len=27+rand()*117, ink=7+rand()*24;
    const h=3+Math.floor(rand()*8);
    for(let j=0;j<h;j++){
        cut(x+Math.sin(angle)*j*gap+rand()*11, y-Math.cos(angle)*j*gap+rand()*13,
            angle+rand()*.067,len*(.4+.6*rand()),.56+rand()*.88,ink*(.5+.6*rand()));
    }
}
for(let i=0;i<23600;i++) cut(N*rand(),N*rand(),rand()*Math.PI,3+rand()**4*31,.48+rand()**4*3,11+rand()*54);
for(let i=0;i<670;i++) cut(N*rand(),N*rand(),rand()*Math.PI,23+rand()*140,.5+rand()*1.9,9+rand()*38);

const raw=Buffer.alloc(N*(3*N+1));
let energy=0, sum=0;
for(let y=0;y<N;y++){
    for(let x=0;x<N;x++){
        const p=y*(3*N+1)+3*x+1;
        const c=Math.round(Math.max(100,Math.min(255,214+field[x+y*N]+(rand()-.5)*7)));
        raw[p]=raw[p+1]=raw[p+2]=c;
        const linear=((c/255+.055)/1.055)**2.4;
        energy+=linear*linear;
        sum+=linear;
    }
}
const word=v=>{const b=Buffer.alloc(4); b.writeUInt32BE(v); return b;};
function chunk(type,data) {
    const bytes=Buffer.concat([Buffer.from(type),data]);
    return Buffer.concat([word(data.length),bytes,word(crc32(bytes))]);
}
const header=Buffer.concat([word(N),word(N),Buffer.from([8,2,0,0,0])]);
const folder=new URL('../Art/Materials/',import.meta.url);
mkdirSync(folder,{recursive:true});
writeFileSync(new URL('T_Etching.png',folder),Buffer.concat([
    Buffer.from('89504e470d0a1a0a','hex'),chunk('IHDR',header),
    chunk('IDAT',deflateSync(raw,{level:6})),chunk('IEND',Buffer.alloc(0))
]));
console.log('Inverse linear mean',N*N/sum,'relative deviation',Math.sqrt(energy*N*N/sum/sum-1));
