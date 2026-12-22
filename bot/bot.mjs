// Plays the real SWF through real mouse clicks + Space presses. Only reads state; never writes it.
import {open,start,clk} from './lib.mjs';import fs from 'fs';
const H=JSON.parse(fs.readFileSync(process.argv[2]));const tag=process.argv[3]||'g',swf=process.argv[4]||'read.swf';const maxMin=+(process.argv[5]||60);
const {pg,close}=await open(swf);await start(pg);const log=[];const L=s=>{const t=`[${tag}] ${s}`;console.log(t);fs.appendFileSync(`log_${tag}.txt`,t+'\n');};
const COST=[0,15,25,100,50,75,500,200,400,1000,1500,2000,7000,5000,6000,20000,150000],EV=[0,4000,14000,45000,200000];
await pg.evaluate(()=>{window.snap=()=>{const r='_root.',f=+gv(r+'_currentframe');if(f!=13)return {end:f};const n=+gv(r+'ennemies.length'),u=[];for(let i=2;i<n;i++){const k=gv(r+'ennemies.'+i+'.0'),id=+gv(r+'ennemies.'+i+'.1'),s=+gv(r+'ennemies.'+i+'.2');u.push([s,id,+gv(r+'game.ennemies.ennemy'+k+'._x')]);}
 const g=k=>+gv(r+k);return {u,cash:g('cash'),xp:g('xp'),T:g('tech_level'),E:g('etech_level'),tt:g('game.base_comp.tech_timer'),add:g('addons'),sp:[0,g('spot1_turret'),g('spot2_turret'),g('spot3_turret'),g('spot4_turret')],tray:[0,1,2,3,4].map(i=>g('menu.tray.'+i)),tm:g('menu.timer'),P:gv(r+'PAUSED')===true,b1:g('game.ennemies.ennemybase1.health'),b2:g('game.ennemies.ennemybase2.health'),gx:g('game._x')};};});
const snap=()=>pg.evaluate(()=>snap());
let view='main',lastSp=-1999,ip=0,nb=0,taps=0,phase=0,saving=false,f0=0;const live=s=>(s.E-1)*8000+s.tt;
const C=(x,y)=>clk(pg,x,y,28);
const main=async()=>{if(view=='units'){await C(628,40);view='main';}};
const buy=async id=>{if(view!='units'){await C(449,40);view='units';}await C(458+40*((id-1)%3),40);};
const turret=async(spot,id)=>{await main();await C(489,40);await C(449+40*((id-1)%3),40);const y=[0,346,300,253,206][spot];
 for(let i=0;i<4;i++){await pg.mouse.move(60+i,y-3+i);await pg.waitForTimeout(90);await clk(pg,54+i*2,y+i*2,70);await pg.waitForTimeout(90);const s=await snap();if(s.end||s.sp[spot]==id)return;}
 L('turret click missed, cancelling');await C(552,50);await pg.waitForTimeout(80);};
const key=async(h=70)=>{await pg.keyboard.down('Space');await pg.waitForTimeout(h);await pg.keyboard.up('Space');};
const setPause=async want=>{for(let i=0;i<6;i++){const s=await snap();if(s.end||s.P==want)return;await key(70);await pg.waitForTimeout(60);}};
const trainPaused=async()=>{await setPause(true);const t=Date.now();while(Date.now()-t<30000){const s=await snap();if(s.end||!s.tray.some(x=>x))break;await pg.waitForTimeout(40);}await setPause(false);};
const t0=Date.now();let nextLog=0,shots=0,s;await pg.mouse.move(300,200);
while(true){s=await snap();if(s.end){await pg.waitForTimeout(800);await pg.screenshot({path:`end_${tag}.png`});L(`END frame ${s.end} => ${s.end==14?'WIN':'LOSS'} live frames ~${log.lf} real ${((Date.now()-t0)/60000).toFixed(1)} min taps ${taps}`);break;}
 if((Date.now()-t0)/60000>maxMin){L('time limit');break;}
 const lf=live(s);log.lf=lf;let me=0,ne=0,inw=0,near=1e9,nt=0,fx=0;for(const [sd,id,x] of s.u){if(!(x>0))continue;if(sd==2){ne++;if(x>190&&x<(s.T==4?800:s.T==5?730:700))inw++;if(x<near){near=x;nt=id;}}else{me++;if(x>fx)fx=x;}}
 const q=s.tray.filter(x=>x).length,spr=lf>=lastSp+2001;
 if(lf>=nextLog){L(`f${lf} T${s.T}/E${s.E} $${s.cash} xp${s.xp} base ${Math.round(s.b1)} enemy ${Math.round(s.b2)} me${me}+${q} en${ne} tur ${s.sp.slice(1)} taps ${taps}`);nextLog=lf+1000;if(phase&&shots<3){await pg.screenshot({path:`atk_${tag}_${shots++}.png`});}}
 if(!phase&&s.xp>=EV[3]&&(s.cash>=H.jump||(H.late&&(s.E>4||(s.E==4&&s.tt>=H.late))))){phase=1;f0=lf;L(`JUMP at f${lf} cash ${s.cash} xp ${s.xp}`);await setPause(false);}
 const uid=s.T==5?14:11,uc=COST[uid];let contact,refill=false,tapok=true;
 if(!phase)contact=H.dtap>=0&&ne&&near<240&&me+q<=H.dtap;
 else{contact=(me&&((ne&&near-fx<230)||fx>640))||(ne&&near<240);refill=me<=H.R&&(s.cash>=uc*H.rc||(q&&q<5&&s.cash>=uc)||q==5);tapok=!H.tm||nt!=11||(H.tm==2&&me<4);}
 if(contact&&!refill&&tapok&&s.T!=(phase&&s.T<4?s.T:-1)){ // tap rhythm ~225ms with jitter
  const t1=Date.now();await key(60);taps+=.5;const per=225+(Math.random()-.5)*2*(H.jit??35);
  if(!s.P){/*now paused*/const w=Math.min(per,170)-(Date.now()-t1);if(w>0)await pg.waitForTimeout(w);}
  else{const w=per-(Date.now()-t1);
   const fire=spr&&(phase?inw>=2:(inw>=H.sp||(near<230&&inw>=2)));
   if(fire){await clk(pg,614,86,25);const z=await snap();if(z.end)continue;lastSp=live(z);}
   else if(!phase&&q<5&&me+q<H.cap[s.E-1]){const u=H.pat[ip%H.pat.length];if(s.cash>=COST[u]&&(s.sp[1]||near<330||s.cash>=200+COST[u])){if(view!='units'){await clk(pg,449,40,22);view='units';}else{await clk(pg,458+40*((u-1)%3),40,22);const z=await snap();if(z.end)continue;if(z.cash<s.cash)ip++;}}}
   const w2=per-(Date.now()-t1);if(w2>0)await pg.waitForTimeout(w2);}
  continue;}
 if(s.P){await setPause(false);continue;}
 if(!phase){
  if(spr&&(inw>=H.sp||(ne&&near<230&&inw>=2))){await clk(pg,614,86,30);lastSp=lf;continue;}
  if(!s.sp[1]&&s.cash>=200){await turret(1,2);continue;}
  const need=[1200+H.r2,3200+H.r3,7700+H.r4];if(s.add<H.spots-1&&s.cash>=need[s.add]){await main();await C(569,40);continue;}
  let d=false;for(let k=2;k<=s.add+1;k++)if(!s.sp[k]&&s.cash>=200){await turret(k,2);d=true;break;}if(d)continue;
  const u=H.pat[ip%H.pat.length];
  if(ne&&(near<H.dist||me+q<H.min)&&me+q<H.cap[s.E-1]&&q<5&&s.cash>=COST[u]&&(s.sp[1]||near<330||s.cash>=200+COST[u])){await buy(u);ip++;continue;}
 }else{
  if(s.T<4||(s.T==4&&s.E==5&&s.xp>=EV[4]&&s.cash>=H.t5)){await main();await C(609,40);continue;}
  if(spr&&inw>=2){await clk(pg,614,86,30);lastSp=lf;continue;}
  if(q==5||(q&&s.cash<uc&&(!contact||refill))){await trainPaused();continue;}
  if(q<5&&(!contact||refill)){if(s.cash>=uc*(saving?H.wave:1)){saving=false;await buy(uid);nb++;continue;}saving=true;if(!me&&near<430){const z=s.T==5?13:10;if(s.cash>=COST[z]){await buy(z);continue;}}}
 }
 await pg.waitForTimeout(40);}
await close();
