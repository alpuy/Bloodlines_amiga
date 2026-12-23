// node test/html.js rom : usa la pagina en Chromium y deja lo descargado en build/html_out
const{chromium}=require('playwright'),fs=require('fs');(async()=>{const b=await chromium.launch(),o=__dirname+'/../build/html_out';fs.mkdirSync(o,{recursive:true});
for(const t of['adf','hd']){const p=await b.newPage();p.on('pageerror',e=>console.log('ERROR',e.message));await p.goto('file://'+__dirname+'/../html/parcheador.html');await p.check(`input[value=${t}]`);
const t0=Date.now(),[d]=await Promise.all([p.waitForEvent('download',{timeout:60000}),p.setInputFiles('#f',process.argv[2])]);await d.saveAs(o+'/'+d.suggestedFilename());console.log(t,d.suggestedFilename(),fs.statSync(o+'/'+d.suggestedFilename()).size,(Date.now()-t0)+' ms',await p.textContent('#m'));if(t=='adf')await p.screenshot({path:o+'/pagina.png'})}
await b.close()})().catch(e=>{console.log(e);process.exit(1)});
