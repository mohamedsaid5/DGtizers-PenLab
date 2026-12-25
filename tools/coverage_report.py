"""Generate the offline Arabic catalog coverage report from tests/catalog_matrix.cpp."""
import base64
import csv
import sys
from collections import Counter
from pathlib import Path
from html import escape

labels = {
 'synthetic_match': ('كل المواضع', 'طابقت المحاكاة جميع الأزرار والبكرات المدرجة على صورة الموديل.'),
 'pen_zones': ('مناطق بالقلم', 'المس الشريط العلوي بسن القلم وارفعه بعد كل منطقة. الإضاءة تبيّن موضع اللمس فقط إذا وصلت المحاور.'),
 'partial': ('بعض المواضع', 'وصلت المحاكاة إلى جزء من المواضع. الباقي يحتاج عينة من الجهاز.'),
 'unconfirmed': ('إشارة غير مؤكدة', 'وصلت بيانات من المحاكاة من غير تحديد موضع مؤكد على الصورة.'),
 'no_fixture': ('تحتاج عينة', 'توجد خريطة لكن تنقصنا عينة إشارة مطابقة لهذا الإصدار.'),
 'reference_only': ('صورة مرجعية', 'ترتيب الأزرار أو إصدار الجهاز أو مواضعها يحتاج تأكيدًا.'),
 'unknown_controls': ('عدد غير مؤكد', 'عدد الأزرار والبكرات غير مؤكد في الكتالوج.'),
 'no_image': ('الصورة غائبة', 'صورة توزيع الأزرار غير متوفرة.'),
 'separate_remote': ('ريموت منفصل', 'اختَر الريموت من قائمة الأجهزة ثم ابدأ اختبار الأزرار عليه.'),
 'not_applicable': ('بدون أزرار مدمجة', 'لا توجد أزرار مدمجة مسجلة على جسم التابلت في الكتالوج.'),
}
with Path(sys.argv[1]).open(encoding='utf-8-sig',newline='') as src:
    rows=list(csv.DictReader(src))
counts=Counter(r['Status'] for r in rows)
assert sum(counts.values())==len(set(r['ID'] for r in rows))
assert not counts.keys()-labels.keys()
body=[]
# Compare the specific missing panel fixtures to build 9.
new_full={11,62,73,152,153,193,202,222,226}
new_partial={76,136,150,199,200}
open_cases={130,187,205}
watch=new_full|new_partial|open_cases
assert len(watch)==17 and len(new_full)==9
assert counts['synthetic_match']==122
notes={
    11:'لازم يظهر اسم VK640 V2 من الجهاز نفسه، ومعاه تقرير متوافق من ١٣ بايت. اسم الصورة وحده مش كفاية.',
    62:'٤ أزرار وشريط لمس. يلزم إصدار M171 أو M20J مطابق للمنفذ.',
    73:'٨ أزرار وبكرة. يتطلب تقريرًا من ١٢ بايت على 28BD:290B.',
    76:'مفتاحا A وB لهما إشارتان مستقلتان. إشارة C لا تكفي لتأكيد موضع ثالث.',
    130:'يمكن تمييز الجهاز بمعرّف 28BD:2901. ترتيب إشارات الأزرار الستة غير مؤكد.',
    136:'اتحددت مواضع الأزرار الفعلية الـ١٢. مناطق القلم الـ١٦ محتاجة دليل منفصل.',
    150:'اتحددت مواضع الأزرار الفعلية الثمانية. مناطق القلم الـ١٦ محتاجة دليل منفصل.',
    152:'ثلاثة أزرار. لازم يظهر رمز H420 في وصف الجهاز من غير إصدار متعارض.',
    153:'زر واحد على الرسم التوضيحي، بشرط مطابقة إصدار T195.',
    187:'التعرّف على الجهاز يحتاج معرّف USB واسم أو إصدار متوافق. لسه مش متأكدين من إشارات الأزرار الثلاثة.',
    193:'ثمانية أزرار بشرط تطابق وصف HID الفعلي على ويندوز مع 056A:03B2 ومجموعة الاستخدامات من 0910 إلى 0917.',
    199:'٢٠ زرًا. لم نحدد أيّ شريط لمس اتستخدم.',
    200:'١٦ زرًا. لم نحدد أيّ شريط لمس اتستخدم.',
    202:'ستة أزرار وشريط لمس. لازم يتطابق الإصدار M183 أو M20M.',
    205:'تظهر إشارة مشتركة لكل زوج في إصدار M167، فمش ممكن تأكيد اليمين أو الشمال. الشريطان كمان غير مؤكدين.',
    222:'ثمانية أزرار عند مطابقة GS1331 بإصدار مدعوم.',
    226:'١٤ زرًا وشريط لمس عند مطابقة M162.'
}
rows.sort(key=lambda r: int(r["ID"]) not in watch)
for row in rows:
    state=row['Status']
    title,detail=labels[state]
    name=escape(row['Model'])
    code=escape(row['Catalog USB IDs'])
    ix=int(row['ID'])
    if ix in new_full:
        assert state=='synthetic_match',(ix,state)
    if ix==232:detail='الريموت فيه ١١ زر اختصار وبكرتين. ترتيب الإشارات غير مؤكد.'
    if ix in (15,18,20):detail='اختلاف لاحقة الموديل ممكن يغيّر توزيع الأزرار. معرّف USB وحده غير كافٍ.'
    if ix in new_partial:assert state=='partial'
    if ix in open_cases:assert state=='no_fixture'
    if ix in notes:detail=notes[ix]
    if ix in (61,146):detail='تمت محاكاة الأزرار المتاحة. لا يوجد دليل كافٍ على '+('إشارة دوران البكرة.' if ix==61 else 'ضغطة مركز البكرة.')
    if ix==0:detail='حاكينا إشارات SDK وقراءة HID بترتيب ٤، ٢، ١، ٣. اختصارات S وحدها لا تحدد موضع الزر.'
    k,d=int(row['Keys']),int(row['Dials'])
    amount=int(row['Best simulated key and dial count'])
    score=f'{amount} / {k+d}' if state in ('synthetic_match','partial') else '—'
    hardware=f'{k} زر · {d} بكرة' if k+d and state not in ('separate_remote','not_applicable') else ''
    if state=='pen_zones':hardware=f'{k} منطقة بالقلم'
    if ix==232:hardware='١١ اختصار · بكرتان'
    traces=escape(row['Successful synthetic fixtures'] or row['Attempted synthetic fixtures'])
    proof=f'<details><summary>بيانات المحاكاة</summary><small dir="ltr">{traces}</small></details>' if traces else ''
    added='1' if ix in new_full else '0'
    flag='<small class="new">اكتملت المحاكاة في الإصدار ١٠</small>' if added=='1' else ''
    body.append(f'<tr data-watch="{int(ix in watch)}" data-state="{state}" data-new="{added}"><td><bdi dir="ltr">{name}</bdi><small dir="ltr">{code}</small>{flag}</td>'
                f'<td><span>{title}</span></td><td><bdi dir="ltr">{score}</bdi><small>{hardware}</small></td><td>{detail}{proof}</td></tr>')
opts=''.join(f'<option value="{s}">{title} ({counts[s]})</option>' for s,(title,_) in labels.items() if counts[s])
page="""<!doctype html><html lang="ar" dir="rtl"><meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>PenLab · تغطية الأزرار والبكرات</title>
<style>
*{box-sizing:border-box}body{margin:auto;background:#f2f6f6;color:#163442;font:16px/1.65 "Segoe UI",Tahoma,Arial,sans-serif;overflow-wrap:anywhere;max-width:1160px;padding:25px}
header{background:#113547;color:#f6fbfa;border-radius:18px;padding:24px 30px}
strong{color:#8de7d0;font-size:14px;letter-spacing:.05em}h1{font-size:clamp(23px,4vw,32px);line-height:1.45;margin:5px 0}
p{margin:5px 0;max-width:920px}header p{color:#dbebed}
nav{display:flex;align-items:center;flex-wrap:wrap;margin:20px 0 12px;gap:10px}
input,select{min-width:0;max-width:100%;font:inherit;background:white;color:inherit;padding:9px;border:1px solid #becfd2;border-radius:10px}
input{flex:1 1 250px}select{flex:0 1 265px}output{padding:0 6px;font-variant-numeric:tabular-nums}
table{border-spacing:0;width:100%;background:white;overflow:hidden;border-radius:13px;text-align:right}
th,td{padding:12px;border-bottom:1px solid #e3ecef}td:first-child{width:32%;font-weight:600}
th{background:#deebe9}td:last-child{font-size:14px;width:34%}td:nth-child(3){font-weight:600;text-align:center}
small{display:block;font-size:13px;color:#506979;font-weight:400;overflow-wrap:anywhere}
span{display:inline-block;text-align:center;white-space:normal;padding:2px 9px;background:#eaf0f3;border-radius:8px;font-size:14px}
[data-state=synthetic_match] span{background:#d8f5ea;color:#0a5b46}[data-state=partial] span{background:#ffedcb;color:#794506}
#empty{text-align:center;margin:32px 0}footer{margin:20px 0;color:#446473}
@media(max-width:730px){body{padding:12px}header{padding:18px}select{flex:1 1 160px}table,tbody{display:block;background:transparent}thead{display:none}
tr:not([hidden]){display:grid;grid-template-columns:minmax(0,1fr) auto;align-items:center;background:white;padding:8px;margin-bottom:10px;border-radius:12px}
td,td:first-child,td:last-child{width:auto;border:0;padding:6px}td:first-child,td:last-child{grid-column:1/-1}td:nth-child(3){text-align:left}td:last-child{border-top:1px solid #ecf1f3}}
@media print{nav{display:none}body{padding:0}header{color:black;background:white}header p,strong{color:black}tr{break-inside:avoid}}
summary{color:#126451;cursor:pointer;font-size:14px}details{margin:.3rem 0}.new{color:#167258}details.sources{margin:15px 0;padding:12px 18px;border-radius:12px;background:white}
.sources summary{font-weight:700;font-size:16px}.sources a{color:#0c655c;text-decoration:underline;text-underline-offset:3px}
.sources p{margin:.7rem 0}.sources blockquote{background:#ecf4f4;font-size:15px;padding:13px 17px;margin:8px auto;border-radius:9px;line-height:1.55}
</style>
<header><strong dir="ltr">DGtizers · PenLab 1 Beta 10</strong>
<h1>تغطية الأزرار والبكرات</h1>
<p>من أصل ١٧ موديل كانوا محتاجين عينة إشارة، المحاكاة دلوقتي غطت كل المواضع في ٩، وبعضها في ٥، ولسه ٣ محتاجين دليل يحدد مكان الزر.</p>
<p>اكتملت محاكاة ١٢٢ مدخلًا من أصل ٢٣٨، بزيادة ٩ عن الإصدار السابق. جرّبنا اختيار الموديل من بيانات الإشارات المتاحة، ثم استجابة مواضع الأزرار والبكرات على الخريطة. لم نجرب أجهزة فعلية على ويندوز.</p>
<p>مع XPPen اختار «تلقائي» وافتح «الأزرار والبكرات». المكتبة الرسمية بتشتغل تلقائيًا لما يكون فيه جهاز واحد مؤهل. جرّب كل زر لوحده وسيبه، وقارن مكان الإضاءة بالزر اللي ضغطته.</p>
<p>الرقم يعرض عدد المواضع التي وصلتها المحاكاة من إجمالي المواضع المسجلة. الشرطة تعني أن القياس غير متاح. يشمل الكتالوج الألوان والحزم المختلفة.</p></header>
@shots
<details class="sources"><summary>مصادر البيانات وطلب التفاصيل من المصنّع</summary>
<p>الدليل الرسمي بيحدد أنواع الأزرار وأماكنها. ملفات التعريف وبيانات الإدخال هي اللي بتربط المكان بالإشارة. افتح «بيانات المحاكاة» تحت أي نتيجة متاحة لمراجعة معرّف الجهاز وطول التقرير بالبايت ورمز البرنامج الثابت إن وُجد. الإصدارات والألوان اللي ليها نفس اللوحة ممكن تظهر بمعرّف واحد.</p>
<ul>
<li><a href="https://www.ugee.com/developer">UGEE</a> بتذكر M708 في دعم تطوير ويندوز. ده ما يثبتش ترتيب أزرار Q6. <a href="https://developer-docs.wacom.com/docs/icbt/windows/wintab/wintab-basics/">WinTab من Wacom</a> متاح كمسار اختياري للقلم.</li>
<li><a href="https://www.xp-pen.com/developer">XPPen SDK</a> و<a href="https://business.hanvonugee.com/">تخصيص البوردات وواجهات البيانات لدى Hanvon Ugee</a>. يلزم تأكيد دعم كل موديل.</li>
<li><a href="https://www.huion.com/b2b/supports">فريق Huion لطلبات SDK</a> و<a href="https://www.huion.com/products/inspiroy-dial-2">مواصفات Q630M</a>.</li>
<li><a href="https://www.digidraw.com/PenTabletSeries2/TW610TW410">مناطق DigiDraw PenTap</a> و<a href="https://www.digidraw.com/Contact/">دعم Turing Creative</a>.</li>
<li><a href="https://www.bostotablet.com/contact-us/">دعم BOSTO</a> و<a href="https://veikk.com/en-kw/products/voila-l">مواصفات VEIKK Voila L</a>.</li>
<li><a href="https://github.com/OpenTabletDriver/OpenTabletDriver">OpenTabletDriver</a> و<a href="https://github.com/linuxwacom/wacom-hid-descriptors">واصفات Wacom</a> و<a href="https://github.com/linuxwacom/libwacom">خرائط libwacom</a>. مصادر تقنية عامة يمكن مقارنتها بدليل المنتج.</li>
</ul>
<p>نص مقترح لمخاطبة الدعم الفني بعد إضافة الموديلات. الصفحة لا ترسل بيانات ولا تتصل بأي جهة تلقائيًا.</p>
<blockquote lang="en" dir="ltr">We maintain a Windows 10/11 x64 graphics tablet diagnostic tool. Could you provide the read-only SDK or HID input specification for [models and hardware revisions]? We need the USB and Bluetooth identifiers, firmware discriminator, interface, report ID and length, button positions mapped to bit offsets including release, wheel direction and center clicks, and pen button and eraser codes. Please include an annotated sample report for each control, clarify whether data is available before shortcut remapping while your driver is running, and confirm SDK distribution terms. If a board partner maintains this information, please forward this request to their integration team.</blockquote>
</details>
<nav><input id="search" aria-label="بحث عن موديل أو معرّف" type="search" placeholder="اكتب الموديل أو معرّف USB" autocomplete="off">
<select id="filter" aria-label="حالة المحاكاة"><option value="">كل الحالات</option><option value="watch">الموديلات الـ١٧ السابقة</option><option value="new">اكتملت في الإصدار ١٠ (9)</option>@opts</select><output id="count">@total من @total</output></nav>
<table><thead><tr><th>الموديل ومعرّف USB</th><th>نتيجة المحاكاة</th><th>المواضع</th><th>التفسير</th></tr></thead>
<tbody>@body</tbody></table><p id="empty" hidden>مفيش نتيجة مطابقة. جرّب جزء من اسم الموديل أو غيّر الفلتر.</p>
<footer>في اختبار الأزرار والبكرات اضغط كل زر وسيبه، ولف كل بكرة في الاتجاهين. لو ظهر <bdi>S1</bdi> لوحده، فالبرنامج استقبل اختصار من غير رقم الزر. ما تعتبرش ده دليل على عطل.</footer>
<script>
const box=document.getElementById('search'), menu=document.getElementById('filter'), rows=[...document.querySelectorAll('tbody tr')];
const norm=x=>x.toLowerCase().replace(/[\\s:_()–-]/g,'');
const names=rows.map(r=>norm(r.cells[0].textContent+(r.querySelector('details small')?.textContent||'')));
function update(){let n=0;const q=norm(box.value);rows.forEach((r,i)=>{
r.hidden=Boolean((menu.value==='watch'?r.dataset.watch!=='1':menu.value==='new'?r.dataset.new!=='1':menu.value && menu.value!==r.dataset.state)||!names[i].includes(q));if(!r.hidden)n++});
document.getElementById('empty').hidden=n!==0;document.getElementById('count').textContent=n+' من '+rows.length}
box.addEventListener('input',update);menu.addEventListener('change',update);update();
</script></html>"""
shots=''
if len(sys.argv)>3:
    cards=[]
    for file,caption in [('sdk-key-1','الزر الرابع من إشارة SDK'),('real-key-0','الزر الرابع من HID مع اختصار منفصل')]:
        pic=base64.b64encode((Path(sys.argv[3])/(file+'.png')).read_bytes()).decode('ascii')
        cards.append(f'<figure style="margin:.5em 0"><img style="width:100%;height:auto" width="920" height="580" alt="{caption}" src="data:image/png;base64,{pic}"><figcaption>{caption}</figcaption></figure>')
    shots=('<details class="sources"><summary>شوف إضاءة الزر الرابع على XPPen Star G960S Plus</summary>'
            '<p>لقطتان من البرنامج بإشارات محاكاة. جرّب بنفسك من فوق لتحت بالترقيم من ١ إلى ٤، واضغط بالترتيب ٤ ثم ٢ ثم ١ ثم ٣. سيب كل زر قبل اللي بعده. ظهور اختصار مع رقم الزر ما يغيّرش مكان الإضاءة.</p>'
            '<div style="display:grid;gap:14px;grid-template-columns:repeat(auto-fit,minmax(min(310px,100%),1fr))">'+''.join(cards)+'</div></details>')
Path(sys.argv[2]).write_text(page.replace('@shots',shots).replace('@opts',opts).replace('@total',str(len(rows))).replace('@body','\n'.join(body)),encoding='utf-8')
print(len(rows),dict(counts))
