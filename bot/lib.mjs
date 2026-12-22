import {chromium} from 'playwright-core';import http from 'http';import fs from 'fs';import path from 'path';
const root=path.dirname(new URL(import.meta.url).pathname);
export async function open(swf,{fps=0}={}){
 const mt={'.js':'text/javascript','.wasm':'application/wasm','.html':'text/html','.swf':'application/x-shockwave-flash'};
 const srv=http.createServer((q,r)=>{const u=q.url.split('?')[0];if(u=='/'){r.setHeader('content-type','text/html');r.end(`<body style="margin:0"><script>window.RufflePlayer={config:{autoplay:'on',unmuteOverlay:'hidden',splashScreen:false,allowScriptAccess:true,openUrlMode:'deny',letterbox:'off',quality:'low',contextMenu:'off',logLevel:'error'}}</script><script src="/node_modules/@ruffle-rs/ruffle/ruffle.js"></script><div id=c></div>`);return;}
  const f=path.join(root,u);if(!f.startsWith(root)||!fs.existsSync(f)){r.statusCode=404;return r.end();}r.setHeader('content-type',mt[path.extname(f)]||'application/octet-stream');fs.createReadStream(f).pipe(r);});
 await new Promise(r=>srv.listen(0,'127.0.0.1',r));
 const exe=fs.existsSync('/opt/pw-browsers/chromium')&&fs.statSync('/opt/pw-browsers/chromium').isFile()?'/opt/pw-browsers/chromium':'/usr/bin/google-chrome';
 const br=await chromium.launch({executablePath:process.env.CHR||exe,args:['--enable-unsafe-swiftshader','--disable-background-timer-throttling']});
 const pg=await br.newPage({viewport:{width:650,height:450}});pg.on('pageerror',e=>console.log('PE',e.message.slice(0,200)));
 await pg.goto(`http://127.0.0.1:${srv.address().port}/`);
 await pg.evaluate(async(swf)=>{const r=window.RufflePlayer.newest();const p=r.createPlayer();p.style.width='650px';p.style.height='450px';document.getElementById('c').appendChild(p);window.p=p;await p.load({url:'/'+swf,allowScriptAccess:true});window.gv=s=>(p.gv?p.gv(s):p.ruffle().callExternalInterface('gv',s));},swf);
 return {pg,br,close:async()=>{await br.close();srv.close();}};}
export async function start(pg,shots){const fr=()=>pg.evaluate(()=>gv('_root._currentframe'));
 const w=async(f,t=60000)=>{const s=Date.now();while(!(f(await fr()))){if(Date.now()-s>t)throw 'timeout at frame '+await fr();await pg.waitForTimeout(100);}};
 await w(f=>f==4);await pg.waitForTimeout(1500);await clk(pg,322,300,100);await pg.mouse.move(322,240);await pg.waitForTimeout(200);await clkp(pg,300,240);
 await w(f=>f==8);await pg.waitForTimeout(500);if(shots)await pg.screenshot({path:'m1.png'});
 await pg.mouse.move(590,217);await pg.waitForTimeout(200);await clkp(pg,590,217);await w(f=>f==12);await pg.waitForTimeout(300);if(shots)await pg.screenshot({path:'m2.png'});
 await pg.mouse.move(551,253);await pg.waitForTimeout(200);await clkp(pg,551,253);await w(f=>f==13);}
export async function clk(pg,x,y,d=60){await pg.mouse.move(x,y);await pg.waitForTimeout(d);await pg.mouse.down();await pg.waitForTimeout(d);await pg.mouse.up();await pg.waitForTimeout(d);}
export async function hov(pg,x,y){for(let k=0;k<4;k++)for(const [dx,dy] of [[0,0],[6,0],[-6,0],[0,4],[0,-4],[12,2],[-12,2],[20,0],[-20,0],[30,0],[-30,0],[40,0],[-40,0]]){await pg.mouse.move(x+dx,y+dy);await pg.waitForTimeout(100);
 if(await pg.evaluate(()=>getComputedStyle(p.shadowRoot.querySelector('canvas')).cursor)=='pointer')return [x+dx,y+dy];}return null;}
export async function clkp(pg,x,y){const q=await hov(pg,x,y);if(!q){console.log('no button near',x,y);return clk(pg,x,y);}await clk(pg,...q);return q;}
