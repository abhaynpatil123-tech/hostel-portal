const $=s=>document.querySelector(s)||document.createElement('div'), $$=s=>[...document.querySelectorAll(s)];
let KEY=sessionStorage.getItem('adminKey')||'', CFG={}, ROOMS=[], STU=[];
const el=(t,c,x)=>{const e=document.createElement(t);if(c)e.className=c;if(x!==undefined)e.textContent=x;return e};
const toast=m=>{$('#msg').textContent=m;setTimeout(()=>$('#msg').textContent='',4000)};
async function api(path,method='GET',data){
  const o={method,headers:{'X-Admin-Key':KEY}};
  if(data!==undefined){o.body=typeof data==='string'?data:new URLSearchParams(data).toString()}
  const r=await fetch(path,o),j=await r.json().catch(()=>({}));
  if(!r.ok)throw new Error(j.error||'Request failed');return j;
}
/* custom cursor (desktop only) */
if(matchMedia('(pointer:fine)').matches){
  document.body.classList.add('fine');
  const dot=$('#cur-dot'),ring=$('#cur-ring');let x=0,y=0,rx=0,ry=0;
  addEventListener('mousemove',e=>{x=e.clientX;y=e.clientY;dot.style.transform=`translate(${x}px,${y}px)`;
    const h=e.target.closest('a,button,input,select,textarea,.am,.rm');ring.classList.toggle('hov',!!h);dot.classList.toggle('hov',!!h)});
  (function loop(){rx+=(x-rx)*.15;ry+=(y-ry)*.15;ring.style.transform=`translate(${rx}px,${ry}px)`;requestAnimationFrame(loop)})();
}
/* render public content from config */
function render(){
  $('#brand').textContent=CFG.college; $('#hostelName').textContent=CFG.college+' · '+CFG.hostel; $('#tagline').textContent=CFG.tagline;
  document.title='Hostel Portal – '+CFG.college;
  const g=$('#gateBox');g.replaceChildren();
  [['Gate opens',CFG.gate.open],['Gate closes',CFG.gate.close]].forEach(([l,v])=>{const p=el('div','pill pop');p.append(el('b','',v),el('small','',l));g.append(p)});
  g.append(Object.assign(el('p','muted',CFG.gate.lateNote),{style:'flex-basis:100%;margin:0'}));
  const ag=$('#amenGrid');ag.replaceChildren();
  CFG.amenities.forEach((a,i)=>{const c=el('div','am pop');c.style.animationDelay=i*90+'ms';c.append(el('div','ic',a.icon),el('h3','',a.title),el('p','',a.text));ag.append(c)});
  const mg=$('#mealGrid');mg.replaceChildren();
  CFG.meals.forEach((m,i)=>{const c=el('div','am pop');c.style.animationDelay=i*120+'ms';c.append(el('div','ic',m.icon),el('h3','',m.name),el('p','',m.time),el('div','price','₹'+m.price));mg.append(c)});
  const rl=$('#rulesList');rl.replaceChildren();CFG.rules.forEach(r=>rl.append(el('li','',r)));
  $('#contact').textContent=`Warden: ${CFG.contact.warden} · ${CFG.contact.phone} · ${CFG.contact.email}`;
  $('#mMeal').replaceChildren(...CFG.meals.map(m=>{const o=el('option','',`${m.name} (₹${m.price})`);o.value=m.name;return o}));
  $('#cfg').value=JSON.stringify(CFG,null,2);window.afterRender&&afterRender();
}
async function loadRooms(){
  ROOMS=await api('/api/rooms');
  const cap=ROOMS.reduce((a,r)=>a+r.cap,0),occ=ROOMS.reduce((a,r)=>a+r.occ,0);
  const st=$('#stats');st.replaceChildren();
  [['Total beds',cap],['Occupied',occ],['Available',cap-occ]].forEach(([l,v])=>{const p=el('div','pill');p.append(el('b','',v),el('small','',l));st.append(p)});
  const rg=$('#roomGrid');rg.replaceChildren();
  ROOMS.forEach(r=>{const d=el('div','rm '+(r.occ>=r.cap?'full':r.occ?'part':'free'));d.append(el('b','',r.room),el('small','',`${r.occ}/${r.cap} beds`));rg.append(d)});
  if(KEY&&document.getElementById('panel')){await loadAdmin();window.afterAdmin&&await afterAdmin()}
}
async function loadAdmin(){
  STU=ROOMS.flatMap(r=>r.students.map(s=>({...s,room:r.room})));
  const t=$('#stuTable');t.replaceChildren();
  const h=el('tr');['Room','Name','Roll',''].forEach(x=>h.append(el('th','',x)));t.append(h);
  STU.forEach(s=>{const tr=el('tr');[s.room,s.name,s.roll].forEach(x=>tr.append(el('td','',x)));
    const b=el('button','','Vacate');b.onclick=async()=>{if(confirm('Remove '+s.name+' and their meal records?')){await api('/api/students?id='+s.id,'DELETE');await loadRooms()}};
    const td=el('td');td.append(b);tr.append(td);t.append(tr)});
  $('#mStu').replaceChildren(...STU.map(s=>{const o=el('option','',`${s.name} (${s.room})`);o.value=s.id;return o}));
  const log=window.LOG=await api('/api/mess'),tot={};
  log.forEach(l=>tot[l.name]=(tot[l.name]||0)+l.price);
  const tt=$('#totTable');tt.replaceChildren();Object.entries(tot).forEach(([n,v])=>{const tr=el('tr');tr.append(el('td','',n),el('td','','₹'+v));tt.append(tr)});
  const lt=$('#logTable');lt.replaceChildren();
  log.slice().reverse().forEach(l=>{const tr=el('tr');[l.date,l.name,l.meal,'₹'+l.price].forEach(x=>tr.append(el('td','',x)));
    const b=el('button','','×');b.onclick=async()=>{await api('/api/mess?n='+l.n,'DELETE');await loadAdmin()};const td=el('td');td.append(b);tr.append(td);lt.append(tr)});
}
function showPanel(on){$('#loginBox').hidden=on;$('#panel').hidden=!on}
async function guard(fn){try{await fn()}catch(e){toast('⚠ '+e.message)}}
$('#loginBtn').onclick=()=>guard(async()=>{KEY=$('#key').value;await api('/api/login');sessionStorage.setItem('adminKey',KEY);showPanel(true);await loadRooms()});
$('#logout').onclick=()=>{KEY='';sessionStorage.removeItem('adminKey');showPanel(false);loadRooms()};
$('#allocBtn').onclick=()=>guard(async()=>{const r=await api('/api/students','POST',{name:$('#sName').value,roll:$('#sRoll').value,room:$('#sRoom').value});alert('Room '+r.room+' allocated.\nStudent login PIN: '+r.pin+'\nNote it down and give it to the student - it is shown only once.');['#sName','#sRoll','#sRoom'].forEach(s=>$(s).value='');await loadRooms()});
$('#addRoomBtn').onclick=()=>guard(async()=>{await api('/api/rooms','POST',{room:$('#nRoom').value,cap:$('#nCap').value});toast('Room saved');await loadRooms()});
$('#mealBtn').onclick=()=>guard(async()=>{const m=CFG.meals.find(x=>x.name===$('#mMeal').value);
  await api('/api/mess','POST',{id:$('#mStu').value,meal:m.name,price:m.price,date:$('#mDate').value||new Date().toISOString().slice(0,10)});toast('Meal logged');await loadAdmin()});
$('#saveCfg').onclick=()=>guard(async()=>{const c=JSON.parse($('#cfg').value);await api('/api/config','POST',JSON.stringify(c));CFG=c;render();toast('Website updated ✔')});
$$('.tabs [data-t]').forEach(b=>b.onclick=()=>{$$('.tabs [data-t]').forEach(x=>x.classList.toggle('on',x===b));$$('.tab').forEach(t=>t.hidden=t.id!==b.dataset.t)});
/* boot: wait for everything, then lift the loader and reveal sections */
(async()=>{
  CFG=await api('/api/config');render();
  if(KEY){try{await api('/api/login');showPanel(true)}catch{KEY=''}}
  await loadRooms();
  await Promise.all([new Promise(r=>setTimeout(r,1700)),document.readyState==='complete'?0:new Promise(r=>addEventListener('load',r))]);
  $('#loader').classList.add('done');
  const io=new IntersectionObserver(es=>es.forEach(e=>e.isIntersecting&&e.target.classList.add('in')),{threshold:.1});
  $$('.reveal').forEach(s=>io.observe(s));
})();
