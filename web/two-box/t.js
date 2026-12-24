const{chromium}=require('playwright');(async()=>{const b=await chromium.launch({args:['--autoplay-policy=no-user-gesture-required']});
for(const[n,w,h]of[['d',1100,1000],['m',390,900]]){const p=await b.newPage({viewport:{width:w,height:h},hasTouch:n==='m'});const er=[];p.on('pageerror',e=>er.push(e.message));p.on('console',m=>m.type()==='error'&&er.push(m.text()));
await p.goto('file://'+process.cwd()+'/index.html');await p.waitForTimeout(700);await p.click('#go');await p.waitForTimeout(4500);
const r=await p.evaluate(()=>({sw:document.documentElement.scrollWidth,iw:innerWidth,go:document.getElementById('go').textContent}));
await p.screenshot({path:n+'.png'});
if(n==='d'){const o=await p.evaluate(()=>{const t=window.__t,e=t.ex();let r=[];let k=0,m=0;const s0=performance.now();for(let i=0;i<3000;i++){const[a,c]=t.block();for(const x of a)k=Math.max(k,Math.abs(x));for(const x of c)m=Math.max(m,Math.abs(x));}return{cud:k/8388608,syn:m/8388608,ms:performance.now()-s0,realms:3000*128/44.1}});console.log(o);
await p.click('#b0');await p.keyboard.down('-');await p.waitForTimeout(700);await p.screenshot({path:'d2.png'});await p.keyboard.up('-');await p.click('#cable');await p.waitForTimeout(2600);await p.screenshot({path:'d3.png'});}
console.log(n,r,er);await p.close()}await b.close()})()
