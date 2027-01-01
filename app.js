"use strict";
const $=s=>document.querySelector(s), modal=$('dialog'), root=$('main');
function read(k,d){try{return JSON.parse(localStorage.getItem('pl.'+k))??d}catch{return d}}
function save(k,v){try{localStorage.setItem('pl.'+k,JSON.stringify(v));return true}catch{return false}}
let ar=read('ar',true), advanced=read('adv',false),page='home', id=read('model',-1), hid=null,online=false,automatic=false,kind='d',compared=-1, timer;
const T=(a,b)=>ar?a:b, esc=s=>String(s).replace(/[&<>"']/g,c=>({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;',"'":'&#39;'}[c])),
norm=s=>String(s).toLowerCase().replace(/[٠-٩]/g,c=>c.charCodeAt(0)-1632).replace(/[^a-z0-9+]/g,''),
name=d=>d?d.brand+' '+d.name+((d.code&&!norm(d.name).includes(norm(d.code)))?' · '+d.code:''):T('بدون موديل','No model'),
paths={home:'M3 10 12 3 21 10V21H15V14H9V21H3Z',tests:'M2 12h5l3-9 4 18 3-9h5',catalog:'M3 3h7v7H3zM14 3h7v7h-7zM3 14h7v7H3zM14 14h7v7h-7z',history:'M3 5v6h6M3 11a9 9 0 1 1 2 7M12 7v6l4 2',pen:'M3 21l1-6L17 2l5 5L9 20zM14 5l5 5M4 15l5 5',screen:'M2 4h20v13H2zM12 17v4M7 21h10',usb:'M12 20V3M9 6l3-4 3 4M12 17l-6-5V9M12 14l6-5V6M5 8h2v2H5zM17 5h2v2h-2zM10 20a2 2 0 1 1 4 0 2 2 0 1 1-4 0',arrow:'M4 12h16M13 5l7 7-7 7',keys:'M2 5h20v14H2zM5 9h1m3 0h1m3 0h1m3 0h1M6 14h12',pressure:'M3 18a10 10 0 1 1 18 0M12 14l5-6M6 18h12',draw:'M2 17C4 14 8 2 11 5S1 23 11 18 16 7 20 15L22 17',edge:'M3 9V3h6m6 0h6v6m0 6v6h-6m-6 0H3v-6M8 8h8v8H8Z',tilt:'M2 20h20M5 17L17 3l3 3L9 18ZM14 14q3 1 3 4',gap:'M2 13h5l2-6m5 11 3-10 2 5h3',hover:'M2 16l10 5 10-5M2 11l10 5 10-5-10-5Z',cross:'M5 5l14 14M5 19 19 5'};
const icon=k=>`<svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.8" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true"><path d="${paths[k]||paths.tests}"/></svg>`,
btn=(action,text,cls='')=>`<button type="button" data-do="${action}" class="${cls}">${text}</button>`,
title=(s,b='')=>`<div class="line section"><h2>${s}</h2>${b}</div>`,
tile=(key,action,label,info)=>btn(action,icon(key)+'<span class="arrow">'+icon('arrow')+'</span><h3>'+label+'</h3><small>'+info+'</small>','tile'),
img=(d,i=0)=>d?.photos[i]?`<img alt="${esc(name(d))}" loading="lazy" src="${d.photos[i]}">`:`<div class="placeholder">${icon(d?.links?'screen':'pen')}</div>`;
function tell(text){const el=$('output');clearTimeout(timer);el.textContent=text;el.hidden=false;timer=setTimeout(()=>el.hidden=true,4400)}
function pop(t,html){modal.innerHTML=`<div class="line top"><h2>${t}</h2><button aria-label="Close" data-do="close">${icon('cross')}</button></div>${html}`;if(!modal.open)modal.showModal();modal.scrollTop=0}
const tabs=()=>({home:T('الرئيسية','Home'),tests:T('الفحص','Tests'),catalog:T('الكتالوج','Catalog'),history:T('السجل','History')});
function shell(){
 document.documentElement.dir=ar?'rtl':'ltr';document.documentElement.lang=ar?'ar':'en';
 $('aside').innerHTML=`<b class="brand"><img src="studio.ico" alt="">PenLab <small>WEB</small></b><div class="segment">${btn('mode:0',T('مبسّط','Simple'),!advanced?'active':'')}${btn('mode:1',T('متقدّم','Advanced'),advanced?'active':'')}</div><nav>${Object.entries(tabs()).map(([k,v])=>btn('go:'+k,icon(k)+v,page===k?'active':'')).join('')}</nav><a href="https://github.com/mohamedsaid5" target="_blank" rel="noopener">Developed by Glitch ↗</a>`;
 root.innerHTML=`<header><h1>${tabs()[page]}</h1><div class="row">${page==='home'?'':btn('pick',esc(devices[id]?name(devices[id]):T('اختار الموديل','Choose model'))+' ⌄')}${btn('lang',T('English','العربية'))}</div></header><article></article>`
}
const tablet=`<svg viewBox="0 0 340 190" fill="none" stroke="#91ddd9" stroke-width="2"><g transform="translate(24 10) rotate(-5 142 87)"><rect x="6" y="9" width="264" height="167" rx="15" fill="#111f33"/><rect x="30" y="39" width="221" height="118" rx="5" fill="#203853"/><path d="M39 24h14m8 0h14m8 0h14m8 0h14m45 0h14m8 0h14m8 0h14m8 0h14" stroke-linecap="round" stroke-width="6"/><path d="M52 127Q110 40 122 72T94 127Q76 116 155 98T187 130L218 105" stroke="#5ce3c5" stroke-width="5" stroke-linecap="round"/></g><g transform="translate(300 10) rotate(27)"><rect width="17" height="141" rx="8" fill="#27324b"/><path d="M0 136l8 25 9-25M9 83v30" stroke="#c1c0ff" stroke-width="4"/></g></svg>`;
function deviceBox(){
 const d=devices[id],live=online?T('● متصل عبر USB','● USB connected'):hid?T('الجهاز اتفصل','Disconnected'):T('اختيار يدوي','Manual selection');
 return `<div class="hero"><div><span class="tag">${d||hid?live:T('فحص تابلت الرسم','Graphics tablet diagnostics')}</span><h2>${d?esc(name(d)):T('اختار جهازك وابدأ الفحص','Choose a tablet to get started')}</h2>
 ${hid?'<p>'+esc(hid.productName)+' · '+(automatic?T('تعرّف تلقائي','Auto match'):T('راجع الموديل','Check model'))+'</p>':''}
 ${d?'<p>'+T('الأقلام المتوافقة','Compatible pens')+'</p><div class="strip">'+(d.links.map(l=>btn('p:'+l.pen,img(pens[l.pen])+esc(name(pens[l.pen]))+(l.seller?T(' (متجر)',' (seller)'):'')+' ↗')).join('')||T('مفيش قلم موثّق للموديل ده','No listed pen'))+'</div>':'<p>'+T('اكتب الكود اللي على ضهر الجهاز عشان تشوف القلم المتوافق. تقدر تجرّب الرسم والضغط من غير اختيار موديل.','Search the label on the back for compatible pens. Drawing and pressure also work without a model.')+'</p>'}
 <div class="row">${btn('pick',icon('catalog')+(d?T('تغيير الموديل','Change model'):T('اختيار الموديل','Choose model')),'primary')}${btn('usb',icon('usb')+T('توصيل USB','Connect USB'))}${hid?btn('unlink',T('إلغاء الربط','Unlink')):''}</div></div>${d?btn('d:'+id,img(d),'art'):'<div class="art">'+tablet+'</div>'}</div>`
}
function home(){
 $('article').innerHTML=deviceBox()+title(T('اختبارات سريعة','Quick tests'),btn('go:tests',T('كل الاختبارات','All tests')+' '+icon('arrow')))+testTiles(['pressure','pen','draw','grid','keys','screen'])+
 `<p class="info">${T('الويب بيقيس الإشارات اللي المتصفح بيوصلها. لقراءة التعريفات وتقارير الهاردوير الكاملة استخدم','For driver details and native hardware reports, use')} <a href="https://github.com/mohamedsaid5/DGtizers-PenLab/releases/latest">PenLab Windows ↗</a></p>`
}
function listControls(){return `<input type="search" autocomplete="off" placeholder="${T('اسم أو كود الموديل، مثل T1060K أو P05','Name or code, e.g. T1060K or P05')}"><div class="items"></div>`}
function list(picker=false){
 const parent=picker?modal:root, field=parent.querySelector('input'), list=parent.querySelector('.items'),isD=picker||kind==='d';
 function show(){
 const q=norm(field.value);
 const entries=(isD?devices:pens).map((d,i)=>[i,d]).filter(([,d])=>[name(d),...d.aliases,...(d.profiles||[]).flatMap(p=>p.slice(0,3))].some(s=>norm(s).includes(q)));
 if(isD)entries.sort(([i,d],[j,e])=>Number(q!==''&&norm(e.name)===q)-Number(q!==''&&norm(d.name)===q)||Number(j===id)-Number(i===id));
 list.innerHTML=entries.map(([i,d])=>btn((picker?'use':kind)+':'+i,img(d)+'<b dir="auto">'+esc(name(d))+'</b><small>'+(isD&&i===id?(online?T('● متصل','● Connected'):T('✓ المختار','✓ Selected')):isD?T('أقلام متوافقة','Compatible pens')+' · '+d.links.length:T('عرض الأجهزة','View tablets')+' ↗')+'</small>','item'+(isD&&i===id?' active':''))).join('')||'<p>'+T('مفيش نتيجة. جرّب كود أقصر.','No matches. Try a shorter code.')+'</p>'
 }
 field.oninput=show;show();if(picker)field.focus()
}
function pick(){pop(T('اختار الموديل المطابق للملصق','Match the code on the label'),listControls());list(true)}
function catalog(){
 $('article').innerHTML=(devices[id]||hid?deviceBox():'')+title(T('دليل التوافق','Compatibility guide'),'<div class="segment">'+['d','p'].map(k=>btn('kind:'+k,k==='d'?T('الأجهزة','Devices')+' 381':T('الأقلام','Pens')+' 105',kind===k?'active':'')).join('')+'</div>')+listControls();list()
}
function detail(k,i,n=0){
 const isD=k==='d', d=(isD?devices:pens)[i];
 const links=isD?d.links:devices.flatMap((v,j)=>v.links.filter(l=>l.pen===i).map(l=>({...l,device:j})));
 pop(esc(name(d)),`<div class="stack">${btn('zoom',img(d,n),'zoom')}<div class="row">${d.photos.map((_,j)=>btn(k+':'+i+':'+j,j+1,j===n?'active':'')).join('')}${isD?btn('use:'+i,T('استخدم الموديل للفحص','Use for tests'),'primary'):btn('compare:'+i,T('مقارنة بقلم تاني','Compare pen'))}</div>
 <p>${esc(d[ar?'ar':'en']||'')}</p><h3>${isD?T('الأقلام المتوافقة','Compatible pens'):T('الأجهزة المتوافقة','Compatible devices')} · ${links.length}</h3>
 ${links.map(l=>{const v=isD?pens[l.pen]:devices[l.device];return '<div class="strip">'+btn(isD?'p:'+l.pen:'d:'+l.device,img(v)+esc(name(v)))+'<p>'+(l.seller?T('مصدر متجر · ','Seller · '):'')+esc(l[ar?'ar':'en'])+'</p></div>'}).join('')}</div>`)
}
function compare(i){
 if(compared<0||compared===i){compared=i;modal.close();go('catalog','p');tell(T('افتح قلم تاني واضغط مقارنة','Open another pen and choose Compare'));return}
 pop(T('مقارنة الأقلام','Pen comparison'),'<div class="grid" style="grid-template-columns:1fr 1fr">'+[compared,i].map(j=>`<div>${btn('p:'+j,img(pens[j]),'zoom')}<h3>${esc(name(pens[j]))}</h3><p>${esc(pens[j][ar?'ar':'en'])}</p></div>`).join('')+'</div>');compared=-1
}
const filters=[...new Set(['0ED1','2FEB','256C','28BD','056A',...devices.flatMap(d=>(d.profiles||[]).flatMap(p=>(p[2].match(/[a-f\d]{4}:/ig)||[]).map(v=>v.slice(0,4))))])].filter(x=>parseInt(x,16)>0).map(x=>({vendorId:parseInt(x,16)}));
function pair(dev){
 hid=dev;online=true;const pn=dev.productName||'',usb=[dev.vendorId,dev.productId].map(n=>n.toString(16).toUpperCase().padStart(4,'0')).join(':');
 const tokens=pn.toUpperCase().replace(/T[- _]?1060[- _]?K\b/g,'T1060K').split(/[^A-Z0-9]+/);
 const found=devices.map((d,i)=>[i,d]).filter(([,d])=>d.profiles?.some(p=>(p[2].includes(usb)||usb==='0ED1:7821'&&d.brand.toUpperCase()==='BOSTO')&&norm(p[1]).length>=4&&tokens.includes(norm(p[1]).toUpperCase())));
 id=found.length===1&&!/1060K[ _-]+D|1060[ _-]?PRO/i.test(pn)?found[0][0]:-1;automatic=id>=0;go('home');if(id<0)pick()
}
async function connect(){
 if(!navigator.hid){pop('USB','<p>'+T('المتصفح ده مش بيدعم WebHID. جرّب Chrome أو Edge على الكمبيوتر، أو اختار الموديل يدوي.','WebHID unavailable. Try desktop Chrome or Edge, or select manually.')+'</p>'+btn('pick',T('اختيار يدوي','Choose manually')));return}
 try{const [d]=await navigator.hid.requestDevice({filters});if(d){const resume=state?.monitor?state.key:null;pair(d);if(resume&&id>=0){go("tests");openTest(resume)}}}catch{tell(T('تعذّر الربط. تقدر تختار يدوي.','Could not connect. Try manual selection.'))}
}
function go(k,scope='d'){
 cleanup();modal.close();page=k;kind=scope;shell();({home,tests:testsPage,catalog,history:historyPage})[page]();scrollTo(0,0)
}
document.addEventListener('click',e=>{
 const el=e.target.closest('[data-do]');if(!el)return;
 const [k,v,n]=el.dataset.do.split(':'),i=Number(v);
 switch(k){
 case 'lang':ar=!ar;save('ar',ar);go(page);break;
 case 'mode':advanced=!!i;save('adv',advanced);go(page);break;
 case 'go':go(v);break;
 case 'kind':kind=v;catalog();break;
 case 'close':modal.close();break;
 case 'pick':pick();break;
 case 'use':id=i;automatic=false;if(!hid)save('model',i);go(page==='catalog'?'home':page);break;
 case 'd':case 'p':detail(k,i,Number(n)||0);break;
 case 'zoom':el.classList.toggle('full');break;
 case 'compare':compare(i);break;
 case 'usb':connect();break;
 case 'unlink':hid=null;online=automatic=false;id=-1;save('model',-1);go('home');break;
 default:testAction(k,v,el)
 }
});
