# mkhtml.py: crea html/parcheador.html con el parche dentro (disquete ADF o ZIP para disco duro)
import base64,json,os
H=os.path.dirname(os.path.abspath(__file__));R=os.path.join(H,'..')
b=base64.b64encode(open(R+'/parche/bloodlines_amiga.bps','rb').read()).decode()
txt=open(H+'/leeme_hd.txt').read()
P=r'''<!DOCTYPE html><html lang="es"><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1"><title>Bloodlines a Amiga 1200</title>
<style>body{font:17px/1.5 system-ui,sans-serif;max-width:36rem;margin:3rem auto;padding:0 1rem;background:#17131c;color:#eee}
.d{display:block;border:2px dashed #a44;border-radius:12px;padding:2.5rem 1rem;text-align:center;cursor:pointer}.d.o{background:#2c1d26}.d input{margin-top:1rem;max-width:100%}
fieldset{border:0;padding:0;margin:1.5rem 0}fieldset label{display:block;padding:.3rem 0}#m{min-height:3rem;font-weight:600}small{color:#bbb}</style>
<h1>Castlevania Bloodlines para Amiga 1200</h1>
<p>Elige tu ROM de Mega Drive (USA; ZIP, BIN, MD o GEN). La conversión se hace aquí mismo: nada sale de tu equipo.</p>
<fieldset><legend>Resultado</legend><label><input type="radio" name="t" value="adf" checked> Disquete ADF autoarrancable</label><label><input type="radio" name="t" value="hd"> ZIP con el ejecutable para disco duro</label></fieldset>
<fieldset><legend>Refresco de pantalla (el juego va a la misma velocidad)</legend><label><input type="radio" name="z" value="1" checked> 50 Hz (PAL): más fases van al máximo de imágenes</label><label><input type="radio" name="z" value="0"> 60 Hz (NTSC): desplazamiento más regular, como el original</label></fieldset>
<fieldset><legend>Imágenes por segundo al arrancar (con memoria fast)</legend><label><input type="radio" name="m" value="0" checked> Las máximas: hasta 50 o 60, varían según la fase</label><label><input type="radio" name="m" value="2"> Estables: 25 fijas a 50 Hz, 30 fijas a 60 Hz</label></fieldset>
<p>Esto es solo cómo arranca. Durante el juego se cambia con el teclado: F1 máximas, F2 estables, F3 50 Hz, F4 60 Hz.</p>
<label class="d" id="d">Suelta aquí la ROM o elígela<br><input type="file" id="f"></label><p id="m" role="status"></p>
<small>Necesita un Amiga AGA con 68020 o superior y 2 MB de chip RAM. Con 2 MB o más de memoria fast va bastante más fluido.</small>
<script>
const B="@B@",TXT=@T@,NL=String.fromCharCode(10);const P=Uint8Array.from(atob(B),c=>c.charCodeAt(0)),M=t=>document.getElementById('m').textContent=t;
const T=new Uint32Array(256).map((_,n)=>{for(let k=0;k<8;k++)n=n&1?0xEDB88320^(n>>>1):n>>>1;return n>>>0});
const crc=a=>{let c=~0;for(const x of a)c=T[(c^x)&255]^(c>>>8);return ~c>>>0},u32=(a,o)=>new DataView(a.buffer,a.byteOffset).getUint32(o,true),u16=(a,o)=>a[o]|a[o+1]<<8;
async function files(a){if(a.length<30||u32(a,0)!==0x04034b50)return[a];let e=a.length-22;while(e>=0&&u32(a,e)!==0x06054b50)e--;if(e<0)throw Error('ZIP dañado.');let r=[],o=u32(a,e+16);
for(let i=u16(a,e+10);i--;){const m=u16(a,o+10),c=u32(a,o+20),z=u32(a,o+24),h=u32(a,o+42);if(z===1048576){const s=h+30+u16(a,h+26)+u16(a,h+28),q=a.slice(s,s+c);
r.push(m===0?q:new Uint8Array(await new Response(new Blob([q]).stream().pipeThrough(new DecompressionStream('deflate-raw'))).arrayBuffer()))}o+=46+u16(a,o+28)+u16(a,o+30)+u16(a,o+32)}return r}
function bps(p,s){const L=p.length;if(crc(s)!==u32(p,L-12))return null;let i=4,n=()=>{let d=0,k=1;for(;;){const x=p[i++];d+=(x&127)*k;if(x&128)return d;k*=128;d+=k}};n();const o=new Uint8Array(n()),ml=n();i+=ml;let w=0,a=0,b=0;
while(i<L-12){const v=n(),l=Math.floor(v/4)+1,c=v%4;if(c===0){o.set(s.subarray(w,w+l),w);w+=l}else if(c===1){o.set(p.subarray(i,i+l),w);i+=l;w+=l}else{let d=n();d=d%2?-Math.floor(d/2):d/2;if(c===2){a+=d;o.set(s.subarray(a,a+l),w);a+=l;w+=l}else{b+=d;for(let k=0;k<l;k++)o[w++]=o[b++]}}}
if(crc(o)!==u32(p,L-8))throw Error('Error al aplicar el parche.');return o}
/* formato de bloque LZ4: la mejor coincidencia de cada posicion y reparto de coste minimo desde el final */
function lz4(s){const n=s.length,o=new Uint8Array(n+(n>>7)+64),H=new Int32Array(65536).fill(-1),V=new Int32Array(n).fill(-1),M=new Int32Array(n+1),F=new Uint16Array(n+1),C=new Float64Array(n+2),T=new Int32Array(n+1);
let w=0,i=0,a=0;const e=n-5,ext=v=>{while(v>=255){o[w++]=255;v-=255}o[w++]=v};
for(let p=0;p<n-12;p++){const k=Math.imul(s[p]|s[p+1]<<8|s[p+2]<<16|s[p+3]<<24,2654435761)>>>16,m=e-p;let q=H[k],L=p&&M[p-1]>4?M[p-1]-1:3,c=0;if(L>3)F[p]=F[p-1];
while(q>=0&&p-q<65536&&c++<512&&L<m){if(s[q+L]===s[p+L]){let k=0;while(k<m&&s[q+k]===s[p+k])k++;if(k>L){L=k;F[p]=p-q}}q=V[q]}
M[p]=L>3?L:0;V[p]=H[k];H[k]=p}
for(let p=n-1;p>=0;p--){let b=C[p+1]+1.01,t=0;const L=M[p];for(let l=L;l>=4;l--){const c=3+(l>18?1+Math.floor((l-19)/255):0)+C[p+l];if(c<b){b=c;t=l}if(L>300&&l<L-20)break}C[p]=b;T[p]=t}
while(i<n){const L=T[i];if(!L){i++;continue}
const lit=i-a,d=F[i];o[w++]=Math.min(lit,15)<<4|Math.min(L-4,15);if(lit>=15)ext(lit-15);o.set(s.subarray(a,i),w);w+=lit;o[w++]=d&255;o[w++]=d>>8;if(L-4>=15)ext(L-19);i+=L;a=i}
const lit=n-a;o[w++]=Math.min(lit,15)<<4;if(lit>=15)ext(lit-15);o.set(s.subarray(a),w);return o.slice(0,w+lit)}
function monta(r,hd){const v=new DataView(r.buffer),t=[0,1,2,3,4,5].map(i=>v.getUint32(r.length-24+i*4));let p=0;const[prog,port,rel,ld,boot]=t.slice(0,5).map(n=>r.slice(p,p+=n));
const c1=lz4(prog),c2=lz4(port),h=[ld.length];h.push(h[0]+c1.length);h.push(h[1]+c2.length);const tot=(h[2]+rel.length+3)&~3;if(tot>0xff000)throw Error('La imagen no cabe.');
const im=new Uint8Array(tot),q=new DataView(im.buffer);im.set(ld);im.set(c1,h[0]);im.set(c2,h[1]);im.set(rel,h[2]);[...h,tot,port.length,t[5]].forEach((x,i)=>q.setUint32(4+i*4,x));q.setUint32(28,+document.querySelector('input[name=z]:checked').value|+document.querySelector('input[name=m]:checked').value);
if(hd){const e=new Uint8Array(tot+36),x=new DataView(e.buffer);[0x3f3,0,1,0,0,tot/4,0x3e9,tot/4].forEach((y,i)=>x.setUint32(i*4,y));e.set(im,32);x.setUint32(tot+32,0x3f2);return e}
if(tot+1024>901120)throw Error('No cabe en el disquete.');const d=new Uint8Array(901120),x=new DataView(d.buffer);d.set(boot);d.set(im,1024);x.setUint32(16,tot);x.setUint32(4,0);let s=0;for(let i=0;i<256;i++){s+=x.getUint32(i*4);if(s>0xffffffff)s=s-4294967296+1}x.setUint32(4,(~s)>>>0);return d}
function zip(fs){const E=[],D=[];let o=0;const h=(sig,ex,n,d,tail)=>{const v=new DataView(new ArrayBuffer(ex)),L=(p,x)=>v.setUint32(p,x,true),S=(p,x)=>v.setUint16(p,x,true),k=ex===46?2:0;L(0,sig);S(4,20);if(k)S(6,20);
S(10+k,0);S(12+k,0x5A21);L(14+k,crc(d));L(18+k,d.length);L(22+k,d.length);S(26+k,n.length);if(k)L(42,tail);return v};
for(const[n,d]of fs){const m=new TextEncoder().encode(n);E.push(h(0x04034b50,30,m,d),m,d);D.push(h(0x02014b50,46,m,d,o),m);o+=30+m.length+d.length}
const c=D.reduce((a,x)=>a+x.byteLength,0),e=new DataView(new ArrayBuffer(22));e.setUint32(0,0x06054b50,true);e.setUint16(8,fs.length,true);e.setUint16(10,fs.length,true);e.setUint32(12,c,true);e.setUint32(16,o,true);
return new Blob([...E,...D,e])}
async function go(f){if(!f)return;try{M('Trabajando… (unos segundos)');await new Promise(r=>setTimeout(r,50));const hd=document.querySelector('input[name=t]:checked').value==='hd';
for(const s of await files(new Uint8Array(await f.arrayBuffer()))){const r=bps(P,s);if(r){const x=monta(r,hd),n=hd?'bloodlines_amiga_hd.zip':'bloodlines.adf',a=document.createElement('a');
a.href=URL.createObjectURL(hd?zip([['Bloodlines',x],['LEEME.txt',new TextEncoder().encode(TXT)]]):new Blob([x]));a.download=n;a.click();return M('Listo: '+n+' está en tus descargas.')}}
M('Esa ROM no es la esperada: Castlevania - Bloodlines (USA), 1 MB, CRC32 FB1EA6DF.')}catch(e){M('No se pudo convertir: '+e.message)}}
const d=document.getElementById('d');document.getElementById('f').onchange=e=>go(e.target.files[0]);
d.ondragover=e=>{e.preventDefault();d.className='d o'};d.ondragleave=()=>d.className='d';d.ondrop=e=>{e.preventDefault();d.className='d';go(e.dataTransfer.files[0])};
</script></html>'''
open(R+'/html/parcheador.html','w').write(P.replace('@B@',b).replace('@T@',json.dumps(txt)).replace(',NL=String.fromCharCode(10)',''))
