"use strict";
let state=null, tick=0, watcher=null;
const tests=()=>({
 pressure:['pressure',T('ضغط القلم','Pressure'),T('ارسم من الخفيف للتقيل وراقب منحنى الضغط.','Draw from light to firm and watch the pressure curve.')],
 pen:['pen',T('أزرار القلم','Pen switches'),T('لمس السن، الأزرار الجانبية والأستيكة.','Check the tip, side switches and eraser.')],
 draw:['draw',T('الرسم والكتابة','Drawing'),T('ارسم خطوط ودوائر وراجع استمراريتها.','Draw lines and circles and check continuity.')],
 grid:['catalog',T('تغطية السطح','Coverage'),T('مرّر السن على كل خلية لحد ما تنوّر.','Move across each cell to light up the grid.')],
 keys:['keys',T('أزرار الجهاز والبكرات','Keys & dials'),T('جرّب الأزرار بالترتيب وأكّد كل نتيجة.','Try each control and confirm the result.')],
 screen:['screen',T('اختبار الشاشة','Screen check'),T('راجع كل لون وابحث عن بكسلات ثابتة.','Inspect each solid color for stuck pixels.')],
 usb:['usb',T('فحص USB سريع','USB quick check'),T('٣٠ ثانية لمتابعة الاتصال أثناء تحريك الكابل.','Check for disconnects while moving the cable for 30 seconds.')],
 long:['history',T('مراقبة USB','USB watch'),T('راقب الاتصال لمدة ٥ دقايق من غير تحريك الكابل.','Monitor the connection for five minutes without moving the cable.')],
 edge:['edge',T('استجابة الحواف','Edge response'),T('تتبّع الإطار الخارجي بالقلم.','Trace the outer border with your pen.')],
 tilt:['tilt',T('ميل القلم','Tilt'),T('ميّل القلم يمين وشمال وفوق وتحت.','Tilt the pen horizontally and vertically.')],
 gap:['gap',T('استمرارية الخط','Continuity'),T('ارسم خط متصل من غير ما ترفع السن.','Draw continuously without lifting the pen.')],
 hover:['hover',T('التحويم','Hover'),T('حرّك السن فوق السطح من غير لمس.','Move the pen just above the surface.')]
});
function testTiles(keys){return '<div class="grid">'+keys.map(k=>tile(tests()[k][0],'test:'+k,...tests()[k].slice(1))).join('')+'</div>'}
function testsPage(){
 $('article').innerHTML=testTiles(Object.keys(tests()).slice(0,7))+title(T('اختبارات متقدّمة','Advanced tests'))+(advanced?testTiles(Object.keys(tests()).slice(7)):btn('mode:1',T('إظهار الاختبارات المتقدّمة','Show advanced tests')))
}
function cleanup(){if(state?.running)releaseWatch(state);clearInterval(tick);watcher?.disconnect();state=null;$('#screen')?.remove()}
function historyPage(){
 const rows=read('history',[]);
 $('article').innerHTML='<div class="stack"><div class="line"><p>'+T('آخر ٥٠ نتيجة على المتصفح ده بس.','Last 50 records in this browser only.')+'</p>'+btn('print',T('طباعة / PDF','Print / PDF'))+'</div>'+ (rows.map(r=>`<div class="box"><div class="line"><h3>${esc(tests()[r.key]?.[1]||r.key)} · ${esc(r.device)}</h3><small>${new Date(r.date).toLocaleString(ar?'ar-EG':'en-GB')}</small></div><p>${esc(r.result)}</p></div>`).join('')||T('مفيش نتائج محفوظة لسه.','No saved checks yet.'))+'</div>'
}
function record(){
 if(!state)return;
 const s=state, rows=read('history',[]);
 if(s.monitor&&s.running){tell(T('أنهِ المراقبة الأول','Stop monitoring first'));return}
 let result=s.monitor?s.result:s.parts?s.parts.map((x,i)=>x+' '+(s.marks[i]||'—')).join('  ·  ')+' | '+T('تأكيد يدوي','Manual check'):metrics(s);
 if(!result||(!s.monitor&&!s.parts&&!s.count&&!s.hovers)||s.parts&&!s.marks.some(Boolean)){tell(T('جرّب الاختبار الأول','Try the test first'));return}
 if(s.key==='pen')result+=' · '+[...s.signals].join(' / ');
 rows.unshift({key:s.key,result,device:name(devices[id]),date:Date.now()});
 if(save('history',rows.slice(0,50)))go('history');else tell(T('التخزين المحلي مش متاح','Local storage unavailable'))
}
function openTest(k){
 cleanup();const [ic,label,guide]=tests()[k],d=devices[id],p=d?.profiles?.[0];
 const s=state={key:k,marks:[],index:0,count:0,cells:new Set(),peak:0,pressure:0,points:[],maxGap:0,gaps:0,hovers:0,tilt:[0,0],signals:new Set(),monitor:['usb','long'].includes(k),isBosto:d?.brand.toUpperCase()==='BOSTO'&&norm(d.name)==='t1060k'};
 const pen=k==='pen',keys=k==='keys',screen=k==='screen',layout=read('layout.'+id,[2,false]);
 s.keys=keys?Math.min(64,parseInt(p?.[3])||0):layout[0];s.dials=keys?Math.min(16,parseInt(p?.[4])||0):0;s.tail=layout[1];
 $('article').innerHTML=`<div class="line">${btn('go:tests',T('كل الاختبارات','All tests'))}<div class="row">${btn('reset',T('إعادة','Reset'))}${btn('record',T('حفظ النتيجة','Save result'),'primary')}</div></div>${title(label)}<p>${guide}</p><div id="work"></div>`;
 if(s.monitor)return monitor(s);
 const canDraw=!screen&&!keys;
 $('#work').innerHTML=`<div class="test"><div class="stack">${canDraw?`<div class="pad"><canvas id="area"></canvas><span>${pen?T('جرّب القلم هنا وأكّد الجزء اللي استخدمته','Try your pen here and confirm the part you used'):T('ابدأ هنا بالقلم','Start here with your pen')}</span></div><div class="line"><small id="signal" aria-live="polite">${T('في انتظار القلم','Waiting for pen input')}</small><div class="row">${btn('clear',T('مسح الرسم','Clear ink'))}${btn('full',icon('edge')+T('تكبير','Expand'))}</div></div>`:'<div class="box stack" id="visual"></div>'}
 ${pen||keys?'<p class="info">'+T('الإشارة العامة أو أمر المسح ما بيحدّدوش رقم الزر. اختار الجزء اللي جرّبته وسجّل النتيجة بنفسك.','A generic signal or erase command cannot identify a physical switch. Select the control you tried and confirm it.')+'</p>':''}</div>
 <div class="stack box">${pen||screen||keys?'<div id="manual" class="stack"></div>':`<b>${T('قراءات مباشرة','Live readings')}</b><div class="value" id="value">—</div><progress max="1" value="0"></progress><canvas id="plot" width="480" height="110"></canvas><p id="metrics">${T('الضغط كنسبة من إشارة المتصفح','Pressure relative to browser input')}</p><p class="info">${T('القياس لمساحة الرسم الظاهرة. توقف الحركة أو بطء المتصفح ممكن يسبّب فجوة زمنية.','Measurements cover the visible pad. Pauses or browser lag can cause gaps.')}</p>`}</div></div>`;
 if(pen||screen||keys)manual(s);
 if(canDraw)canvas(s);scrollTo(0,0)
}
const colors=['#ffffff','#000000','#ff0000','#00ff00','#0000ff','#808080'];
function manual(s){
 const pen=s.key==='pen',screen=s.key==='screen',range=n=>Array.from({length:n},(_,j)=>j+1);
 s.parts=screen?T(['أبيض','أسود','أحمر','أخضر','أزرق','رمادي'],['White','Black','Red','Green','Blue','Gray']):[...(pen?[T('السن','Tip')]:[]),...range(s.keys).map(j=>T('زر ','Button ')+j),...(pen&&s.tail?[T('أستيكة','Eraser')]:[]),...range(s.dials).flatMap(j=>['↻','↺'].map(dir=>T('بكرة ','Dial ')+j+dir))];
 const count=s.parts.length,done=s.marks.filter(Boolean).length;
 if(screen)$('#visual').innerHTML=`<div style="background:${colors[s.index]};height:35vh;border-radius:14px"></div><p>${T('اضغط على الشاشة للرجوع بعد معاينة اللون.','Tap anywhere to exit the color view.')}</p>${btn('color',T('عرض اللون بملء الشاشة','View full screen'),'primary')}`;
 if(s.key==='keys'){
 $('#visual').innerHTML=(s.isBosto&&s.keys===8?`<div style="position:relative" dir="ltr"><img src="map15.jpg" alt="BOSTO T1060K" style="width:100%;display:block;border-radius:12px">${[24.44,29.14,33.83,38.77,53.58,58.52,63.21,67.9].map((x,i)=>`<button data-do="part:${i}" style="position:absolute;top:25.18%;left:${x}%;transform:translate(-50%,-50%);min-height:0;padding:0;width:4.5%;aspect-ratio:1;font-size:clamp(10px,1vw,16px);background:${s.index===i?'#7059d8':s.marks[i]==='✓'?'#027465':s.marks[i]?'#b83947':'#182536'}">${i+1}</button>`).join('')}</div>`:devices[id]?btn('d:'+id,img(devices[id]),'zoom'):'')+
 '<p>'+T('الأرقام لترتيب التجربة اليدوية. جرّب الزر، وراجع وظيفته في التعريف.','Numbers indicate manual test order. Test each control against its driver assignment.')+'</p>';
 }
 const num=(label,n,max,key)=>`<label class="line">${label}<select data-field="${key}">${[0,...range(max)].map(i=>`<option ${i===n?'selected':''}>${i}</option>`).join('')}</select></label>`;
 $('#manual').innerHTML=(screen?'':num(T('عدد الأزرار','Buttons'),s.keys,pen?3:64,'keys')+(pen?`<label><input type="checkbox" style="min-height:auto" data-field="tail" ${s.tail?'checked':''}> ${T('أستيكة خلفية','Rear eraser')}</label>`:num(T('البكرات','Dials'),s.dials,16,'dials')))+
 (count?`<b class="tag">${T('تأكيد يدوي','Manual check')} · ${done} / ${count}</b><progress value="${done}" max="${count}"></progress><h3>${done===count?T('اكتمل التأكيد','Review complete'):T('جرّب الآن · ','Try now · ')+s.parts[s.index]}</h3><div class="row">${btn('mark:yes',T('سليم','Works'),'primary')}${btn('mark:no',T('فيه مشكلة','Fault'),'danger')}</div><div class="row">${s.parts.map((x,i)=>btn('part:'+i,x+' '+(s.marks[i]||''),i===s.index?'active':'')).join('')}</div>`:T('حدّد عدد الأزرار أو البكرات.','Set the key or dial count.'))
}
document.addEventListener('change',e=>{
 const f=e.target.dataset.field,s=state;if(!f||!s)return;
 s[f]=f==='tail'?e.target.checked:Number(e.target.value);s.marks=[];s.index=0;
 if(s.key==='pen')save('layout.'+id,[s.keys,s.tail]);manual(s)
});
function metrics(s){
 const percent=Math.round(s.peak*100)+'%',k=s.key;
 const main=k==='grid'||k==='edge'?T('التغطية ','Coverage ')+s.cells.size+'/'+(k==='edge'?36:96):k==='tilt'?T('أقصى ميل ','Max tilt ')+s.tilt.join('° / ')+'°':k==='hover'?T('عينات التحويم ','Hover samples ')+s.hovers:k==='gap'?T('فجوات فوق ٨٠ مللي ثانية ','Gaps >80 ms ')+s.gaps+' · '+s.maxGap+' ms':T('أعلى ضغط ','Peak ')+percent;
 return main+' · '+T('عينات التلامس ','Contact samples ')+s.count
}
function canvas(s){
 const area=$('#area'),ctx=area.getContext('2d'),grid=['grid','edge'].includes(s.key),edge=s.key==='edge',signal=$('#signal');
 function squares(){
 if(!grid)return;
 const w=area.width/12,h=area.height/8;
 for(let i=0;i<96;i++){
 const x=i%12,y=Math.floor(i/12);if(edge&&x&&x!==11&&y&&y!==7)continue;
 ctx.fillStyle=s.cells.has(i)?'#287e75':'#1e3147';ctx.fillRect(x*w+1,y*h+1,w-2,h-2)
 }}
 watcher=new ResizeObserver(()=>{
 const copy=document.createElement('canvas');copy.width=area.width;copy.height=area.height;copy.getContext('2d').drawImage(area,0,0);
 area.width=area.clientWidth*devicePixelRatio;area.height=area.clientHeight*devicePixelRatio;
 ctx.drawImage(copy,0,0,area.width,area.height);s.prev=null;squares()
 });watcher.observe(area);
 const draw=ev=>{
 if(ev.pointerType!=='pen'&&s.key!=='draw'){signal.textContent=T('دي إشارة ماوس أو لمس. استخدم قلم بيدعم الضغط.','Mouse or touch input. Use a pressure-sensitive pen.');return}
 const pen=ev.pointerType==='pen', b=ev.buttons, erase=!!(b&32), side=!!(b&30), tip=!!(b&1)&&!erase&&!side;
 const msg=erase?T('وصل أمر مسح','Erase mode received'):side?T('وصلت إشارة جانبية','Side signal received'):tip?T('السن','Tip'):T('تحويم','Hover');
 if(pen&&(erase||side||tip))s.signals.add(msg);
 if(pen&&!b&&ev.type==='pointermove')s.hovers++;
 if(s.key==='pen'&&ev.type==='pointerup'){s.prev=null;return}
 signal.textContent=(pen?'Pen':ev.pointerType)+' · '+msg+(side||erase?' · '+b:'');
 const r=area.getBoundingClientRect(),x=(ev.clientX-r.left)/r.width,y=(ev.clientY-r.top)/r.height;
 s.pressure=pen&&tip?ev.pressure:0;
 if(pen)s.tilt=[Math.max(s.tilt[0],Math.abs(ev.tiltX)),Math.max(s.tilt[1],Math.abs(ev.tiltY))];
 if(x<0||y<0||x>=1||y>=1){s.prev=null;return}
 $('.pad span').hidden=true;
 if(tip){
 s.count++;s.peak=Math.max(s.peak,s.pressure);
 const time=ev.timeStamp,point=[x*area.width,y*area.height,time],last=s.prev||point;
 const gap=Math.round(time-last[2]);if(gap>80)s.gaps++;s.maxGap=Math.max(s.maxGap,gap);
 if(grid){let col=Math.floor(x*12),row=Math.floor(y*8);if(!edge||col===0||col===11||row===0||row===7)s.cells.add(row*12+col);squares()}
 else if(s.key!=='hover'){ctx.beginPath();ctx.moveTo(last[0],last[1]);ctx.lineTo(point[0]+0.01,point[1]);ctx.strokeStyle='#64e3c8';ctx.lineWidth=(pen?1+10*s.pressure:3)*devicePixelRatio;ctx.lineCap='round';ctx.stroke()}
 s.prev=point;
 }else s.prev=null;
 if(s.key!=='pen'){
 const k=s.key,value=grid?s.cells.size/(edge?36:96):s.pressure;
 $('#value').textContent=k==='gap'?s.maxGap+' ms':k==='hover'?s.hovers:k==='tilt'?[ev.tiltX,ev.tiltY].join('° / ')+'°':!pen?'—':Math.round(value*100)+'%';
 $('progress').value=value;$('#metrics').textContent=metrics(s);
 const plot=$('#plot').getContext('2d');s.points.push(value);if(s.points.length>120)s.points.shift();
 plot.clearRect(0,0,480,110);plot.beginPath();s.points.forEach((v,i)=>plot.lineTo(i*4,105-v*100));plot.strokeStyle='#a7a3fb';plot.lineWidth=3;plot.stroke()
 }};
 for(const key of ['pointerdown','pointermove','pointerup'])area.addEventListener(key,e=>{
 e.preventDefault();if(key==='pointerdown'){area.setPointerCapture(e.pointerId);s.prev=null}
 const samples=e.getCoalescedEvents?.();if(samples?.length)for(const sample of samples)draw(sample);else draw(e)
 });
 area.onpointercancel=area.onpointerleave=()=>s.prev=null;area.oncontextmenu=e=>e.preventDefault()
}
function monitor(s){
 const quick=s.key==='usb',duration=quick?30:300;
 $('#work').innerHTML=`<div class="box stack section"><h3>${online?esc(hid.productName):T('وصّل جهازك واسمح للمتصفح بالوصول','Connect a device and grant access')}</h3><p>${T('بيرصد فصل الجهاز ورجوعه وكمان تقارير HID لو متاحة. غياب التقارير لوحده مش دليل عطل. خليك في الصفحة.','Tracks connection events and available HID reports. Silence alone is inconclusive. Keep this tab visible.')}</p><div id="clock" class="value">${duration} s</div><progress value="0" max="${duration}"></progress><h3 id="step"></h3><p id="stats"></p><div id="run">${online?btn('begin',T('ابدأ المراقبة','Start monitoring'),'primary'):btn('usb',T('ربط USB','Connect USB'),'primary')}</div></div>`;
 s.duration=duration;s.drops=[];s.returns=0;s.reports=0;s.paused=false;s.running=false
}
async function startWatch(s){
 if(!hid||!online||s.running)return;
 s.device=hid;s.start=performance.now();s.running=true;$('#run').innerHTML=btn('stop',T('إنهاء المراقبة','Stop monitoring'));
 s.listener=()=>s.reports++;
 s.device.addEventListener('inputreport',s.listener);
 const check=()=>{
 const t=Math.min(s.duration,(performance.now()-s.start)/1000);
 $('#clock').textContent=Math.ceil(s.duration-t)+' s';$('progress').value=t;
 $('#step').textContent=!online?T('الجهاز اتفصل. أعد توصيل نفس الجهاز.','Disconnected. Reconnect the same tablet.'):s.duration===300?T('استخدم الجهاز عادي وسيب الكابل ثابت.','Use normally with cable still.'):T(['ثبّت الكابل وارسم دوائر.','حرّك الكابل برفق عند التابلت.','حرّك الكابل برفق عند الكمبيوتر.'],['Keep still and draw circles.','Gently move the cable at the tablet.','Gently move the cable at the PC.'])[Math.min(2,Math.floor(t/10))];
 $('#stats').textContent=T('مرات الفصل ','Disconnects ')+s.drops.length+T(' · رجوع ',' · Returns ')+s.returns+' · HID '+(s.device.opened?s.reports:'—');
 if(t>=s.duration)finish(s)
 };
 tick=setInterval(check,200);check();
 if(!s.device.opened)try{await s.device.open();s.opened=true;if(!s.running)releaseWatch(s)}catch{}
}
function releaseWatch(s){
 s.running=false;s.device.removeEventListener('inputreport',s.listener);
 if(s.opened&&s.device.opened)s.device.close().catch(()=>{})
}
function finish(s){
 clearInterval(tick);const elapsed=Math.min(s.duration,Math.round((performance.now()-s.start)/1000));
 const data=s.device.opened?s.reports:'—';releaseWatch(s);
 const advice=s.drops.length?T('جرّب كابل بيانات سليم وكرّر على منفذ تاني لعزل السبب.','Repeat with a known-good cable, then another port to isolate the cause.'):T('مفيش فصل مرصود في الفترة دي.','No disconnect observed in this interval.');
 s.result=elapsed+' s · '+T('الفصل بالثواني ','Disconnect times in seconds ')+(s.drops.join(', ')||'—')+T(' · رجوع ',' · Returns ')+s.returns+' · HID '+data+' · '+advice+(s.paused?T(' الصفحة كانت في الخلفية، القياس محدود.',' Background tab, limited readings.'):'');
 $('#step').textContent=T('انتهت المراقبة','Monitoring ended');$('#stats').textContent=s.result;$('#run').innerHTML=btn('reset',T('جرّب تاني','Try again'))
}
document.addEventListener('visibilitychange',()=>{if(document.hidden&&state?.running)state.paused=true});
if(navigator.hid){
 navigator.hid.addEventListener('disconnect',({device})=>{
 if(device!==hid)return;online=false;
 if(state?.running){state.drops.push(((performance.now()-state.start)/1000).toFixed(2));return}
 go('home')
 });
 navigator.hid.addEventListener('connect',({device})=>{
 if(device===hid){online=true;if(state?.running){state.returns++;return}if(!state)go('home')}
 else if(!hid&&!state&&!modal.open&&page==='home'&&filters.some(f=>f.vendorId===device.vendorId))pair(device)
 });
 navigator.hid.getDevices().then(list=>{const a=list.filter(d=>filters.some(f=>f.vendorId===d.vendorId));if(a.length===1&&!hid&&!state&&page==='home'&&!modal.open&&id<0)pair(a[0])}).catch(()=>{})
}
function testAction(k,v){
 const s=state;
 if(k==='test'){openTest(v);return}
 if(k==='print'){print();return}
 if(!s)return;
 switch(k){
 case 'reset':openTest(s.key);break;
 case 'clear':{const c=$('#area');c.getContext('2d').clearRect(0,0,c.width,c.height);s.prev=null;watcher.unobserve(c);watcher.observe(c);break}
 case 'full':if($('.pad').requestFullscreen)$('.pad').requestFullscreen().catch(()=>tell(T('تعذّر التكبير','Fullscreen unavailable')));else tell(T('التكبير غير متاح','Fullscreen unavailable'));break;
 case 'part':s.index=Number(v);manual(s);break;
 case 'mark':s.marks[s.index]=v==='yes'?'✓':'×';for(let i=1;i<s.parts.length;i++){let j=(s.index+i)%s.parts.length;if(!s.marks[j]){s.index=j;break}}manual(s);break;
 case 'record':record();break;
 case 'begin':startWatch(s);break;
 case 'stop':finish(s);break;
 case 'color':{const b=document.createElement('button');b.id='screen';b.style.background=colors[s.index];b.ariaLabel='Exit';document.body.append(b);b.onclick=()=>b.remove();b.onkeydown=e=>{if(e.key==='Escape')b.remove()};b.focus();b.requestFullscreen?.().catch(()=>{});break}
 }
}
go('home');
