const H=s=>String(s).replace(/[&<>"]/g,c=>({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;'}[c]));
const iso=d=>d.toISOString().slice(0,10), today=()=>iso(new Date());
const MON=m=>new Date(m+'-01T00:00:00Z').toLocaleString('en-IN',{month:'long',year:'numeric',timeZone:'UTC'});
const sum=a=>a.reduce((x,e)=>x+e.price,0);
/* theme */
function setTheme(t){document.documentElement.dataset.theme=t;try{localStorage.setItem('theme',t)}catch{}$('#themeBtn').textContent=t==='dark'?'☀️':'🌙'}
let th='dark';try{th=localStorage.getItem('theme')||(matchMedia('(prefers-color-scheme: light)').matches?'light':'dark')}catch{}
setTheme(th);$('#themeBtn').onclick=()=>setTheme(document.documentElement.dataset.theme==='dark'?'light':'dark');
/* charts */
function bars(host,labels,vals){const mx=Math.max(1,...vals),W=Math.max(300,labels.length*48),Hh=150;let s=`<svg class="chart" viewBox="0 0 ${W} ${Hh+26}">`;
  vals.forEach((v,i)=>{const h=v/mx*Hh,x=i*48+8;s+=`<rect class="bar" x="${x}" y="${Hh-h}" width="32" height="${h}" rx="5"/><text x="${x+16}" y="${Hh-h-4}" text-anchor="middle">₹${v}</text><text class="lb" x="${x+16}" y="${Hh+16}" text-anchor="middle">${H(labels[i])}</text>`});
  host.innerHTML=vals.length?s+'</svg>':'<p class="muted">No data yet.</p>'}
/* gallery */
function afterRender(){const g=$('#galGrid');g.replaceChildren();
  (CFG.gallery||[]).forEach((p,i)=>{const t=el('div','tile pop');t.style.animationDelay=i*80+'ms';
    t.style.backgroundImage=p.src?`url("${p.src}")`:`linear-gradient(135deg,hsl(${i*55+200} 60% 38%),hsl(${i*55+250} 70% 22%))`;
    if(!p.src)t.append(el('span','',p.emoji||'🏠'));t.append(el('small','',p.caption||''));
    t.onclick=()=>{const l=$('#lb');l.replaceChildren(t.cloneNode(true));l.hidden=false};g.append(t)})}
$('#lb').onclick=()=>$('#lb').hidden=true;
/* billing helpers */
function info(m,paid){const [y,mo]=m.split('-').map(Number),last=iso(new Date(Date.UTC(y,mo,0))),due=iso(new Date(Date.UTC(y,mo,0)+(CFG.billing?.graceDays??7)*864e5)),t=today();
  return{last,due,st:paid?'paid':t<last?'running':t<=due?'due':'overdue'}}
const fmt=d=>new Date(d+'T00:00:00Z').toLocaleDateString('en-IN',{day:'2-digit',month:'short',year:'numeric',timeZone:'UTC'});
function byMonth(es){const g={};es.forEach(e=>{const m=(e.date||'').slice(0,7);if(m)(g[m]=g[m]||[]).push(e)});return g}
function showBill(who,m,es,inf){const v=$('#billView');v.replaceChildren();
  v.append(el('h3','',CFG.college+' – Hostel Mess Bill'),el('p','',`${who.name} · Roll ${who.roll} · Room ${who.room}`),el('p','','Month: '+MON(m)));
  const t=el('table'),h=el('tr');['Date','Meal','Amount'].forEach(x=>h.append(el('th','',x)));t.append(h);
  es.slice().sort((a,b)=>a.date<b.date?-1:1).forEach(e=>{const r=el('tr');[fmt(e.date),e.meal,'₹'+e.price].forEach(x=>r.append(el('td','',x)));t.append(r)});
  v.append(t,el('div','tot','Total: ₹'+sum(es)));
  v.append(el('p','',inf.st==='paid'?'Status: PAID ✔':`Status: ${inf.st==='running'?'month in progress':'UNPAID'} · Pay at ${CFG.billing?.payAt||'Reception'} by ${fmt(inf.due)}`));
  const b=el('button','noprint','Print / Save as PDF');b.onclick=()=>print();const c=el('button','noprint','Close');c.style.marginLeft='8px';c.onclick=()=>$('#billModal').hidden=true;
  v.append(b,c);$('#billModal').hidden=false}
/* student side */
let TOK=sessionStorage.getItem('tok')||'';
async function loadMe(){const r=await fetch('/api/me',{headers:{'X-Token':TOK}});if(!r.ok){TOK='';sessionStorage.removeItem('tok');$('#sLogin').hidden=false;$('#sDash').hidden=true;return}
  const me=await r.json(),paid=new Set(me.bills.map(b=>b.month)),g=byMonth(me.entries),d=$('#sDash');d.replaceChildren();$('#sLogin').hidden=true;d.hidden=false;
  const top=el('div','card');top.append(el('h3','',`Welcome, ${me.name}`),el('p','muted',`Room ${me.room} · Roll ${me.roll}`));const lo=el('button','','Logout');lo.onclick=()=>{TOK='';sessionStorage.removeItem('tok');d.hidden=true;$('#sLogin').hidden=false};top.append(lo);d.append(top);
  Object.keys(g).sort().reverse().forEach(m=>{const i=info(m,paid.has(m)),tot=sum(g[m]);
    if(i.st==='due'||i.st==='overdue'){const b=el('div','banner '+(i.st==='overdue'?'bad':''));b.append(el('b','',`Reminder: mess bill for ${MON(m)} is ₹${tot}.`),el('p','',`Please pay at the ${CFG.billing?.payAt||'Hostel Reception'} by ${fmt(i.due)}${i.st==='overdue'?' – OVERDUE':''}.`));d.append(b)}});
  const cur=today().slice(0,7),cs=g[cur]||[],c=el('div','card');c.append(el('h3','',`This month: ₹${sum(cs)}`));const ch=el('div');c.append(ch);d.append(c);
  const days={};cs.forEach(e=>days[e.date.slice(8)]=(days[e.date.slice(8)]||0)+e.price);bars(ch,Object.keys(days).sort(),Object.keys(days).sort().map(k=>days[k]));
  const bc=el('div','card'),t=el('table');bc.append(el('h3','','My bills'));
  Object.keys(g).sort().reverse().forEach(m=>{const i=info(m,paid.has(m)),r=el('tr');r.append(el('td','',MON(m)),el('td','','₹'+sum(g[m])));const s=el('td'),tg=el('span','tag '+i.st,{paid:'Paid',running:'Running',due:'Due by '+fmt(i.due),overdue:'Overdue'}[i.st]);s.append(tg);r.append(s);
    const b=el('button','n','View bill');b.onclick=()=>showBill(me,m,g[m],i);const td=el('td');td.append(b);r.append(td);t.append(r)});
  bc.append(t);d.append(bc)}
$('#sdBtn').onclick=()=>guard(async()=>{const r=await api('/api/slogin','POST',{roll:$('#sdRoll').value,pin:$('#sdPin').value});TOK=r.token;sessionStorage.setItem('tok',TOK);$('#sdPin').value='';await loadMe()});
if(TOK)loadMe();
/* warden side */
async function afterAdmin(){
  [...$('#stuTable').rows].slice(1).forEach((tr,i)=>{const s=STU[i],b=el('button','n','Reset PIN');b.onclick=()=>guard(async()=>{const r=await api('/api/resetpin','POST',{id:s.id});alert('New PIN for '+s.name+': '+r.pin)});const td=el('td');td.append(b);tr.append(td)});
  const paid=await api('/api/bills'),P=new Set(paid.map(b=>b.id+'|'+b.month)),m=$('#bMonth').value||(($('#bMonth').value=today().slice(0,7)),today().slice(0,7));
  const t=$('#bTable');t.replaceChildren();const h=el('tr');['Student','Room','Total','Status',''].forEach(x=>h.append(el('th','',x)));t.append(h);let due=0,got=0;
  STU.forEach(s=>{const es=LOG.filter(l=>l.id===s.id&&l.date.startsWith(m)),tot=sum(es),isPaid=P.has(s.id+'|'+m),i=info(m,isPaid);
    if(tot){isPaid?got+=tot:due+=tot}const r=el('tr');r.append(el('td','',s.name),el('td','',s.room),el('td','','₹'+tot));
    const st=el('td');st.append(el('span','tag '+i.st,tot?{paid:'Paid',running:'Running',due:'Due '+fmt(i.due),overdue:'Overdue'}[i.st]:'No meals'));r.append(st);
    const td=el('td'),v=el('button','n','View bill');v.onclick=()=>showBill({name:s.name,roll:s.roll,room:s.room},m,es,i);td.append(v);
    if(tot){const p=el('button',isPaid?'':'g',isPaid?'Mark unpaid':'Mark paid');p.onclick=()=>guard(async()=>{await api('/api/pay','POST',{id:s.id,month:m,paid:isPaid?0:1,date:today()});await afterAdmin()});td.append(p)}
    r.append(td);t.append(r)});
  $('#bSum').textContent=`Collected ₹${got} · Pending ₹${due}`;
  const by={};LOG.filter(l=>l.date.startsWith(m)).forEach(l=>by[l.meal]=(by[l.meal]||0)+l.price);bars($('#bChart'),Object.keys(by),Object.values(by))}
$('#bMonth').onchange=()=>guard(afterAdmin);
