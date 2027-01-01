from pathlib import Path
import pymupdf as pdf
import sys
src,base,out=map(Path,sys.argv[1:])
out.mkdir(exist_ok=True)
for lang in ('AR','EN'):
 ar=lang=='AR'
 langcode=lang.lower()
 old=pdf.open(base/(lang+'.pdf'))
 assert len(old)==132
 doc=pdf.open()
 order=['home','model','catalog','buttons','unassigned']
 captions=[
 ('الجهاز والقلم المتوافق','راجع اسم الجهاز والقلم في الرئيسية. لو الاسم غلط، اضغط «تغيير الموديل».'),
 ('تحديد الموديل','اكتب الكود المطبوع على ظهر الجهاز واختار الإصدار المطابق. تقدر ترجع للوضع التلقائي من نفس النافذة.'),
 ('الكتالوج','الكتالوج بيفتح على الأجهزة. اختار اسم القلم المتوافق عشان تشوف صورته والأجهزة اللي بيشتغل عليها.'),
 ('أزرار التابلت','جرّب الزر المحدد وسجّل النتيجة عشان تنتقل للي بعده. الأرقام هنا لترتيب الفحص اليدوي.'),
 ('أزرار القلم','لو وصل أمر مسح أو إشارة من غير رقم، حدّد الزر اللي جرّبته وأكّد النتيجة. اختبر الأستيكة لوحدها.')] if ar else [
 ('Tablet and compatible pen','Check Home for the selected model and matching pen. Select Change model if the device name looks wrong.'),
 ('Choose the exact model','Search for the code on the back of the tablet and confirm the correct revision. Automatic clears the override.'),
 ('Devices in the catalog','The catalog opens on Devices. Select the linked pen to see its photos and compatible tablets.'),
 ('Tablet keys','Press the highlighted control and confirm the result to advance. The numbers show the manual test order.'),
 ('Pen buttons','If you see an erase command or an unnumbered signal, choose the part you used and record its result. Test the tail separately.')]
 toc=[]
 for i,(key,(title,hint)) in enumerate(zip(order,captions)):
  toc.append([1,title,i+1])
  page=doc.new_page(width=1200,height=912)
  page.draw_rect(page.rect,fill=(.047,.08,.125),color=None)
  page.insert_text((32,37),'PenLab    /    2.1.0 Beta     +     BOSTO T1060K',fontname='hebo',fontsize=16,color=(.37,.90,.80))
  page.insert_text((1100,37),f'{lang}   {i+1:02} / 05',fontname='hebo',fontsize=14,color=(.70,.78,.92))
  def line(y,text,size,bold=False):
   font=('NotoSansArabic-' if ar else 'Inter-')+('Bold' if bold else 'Regular')+('.ttf' if ar else '.otf')
   style=f"""@font-face{{font-family:Guide;src:url('{font}')}}body,div{{font-family:Guide;text-align:{'right' if ar else 'left'};font-size:{size}pt;color:{'#ffffff' if bold else '#c1d1e4'};line-height:1.55;margin:0}}"""
   page.insert_htmlbox(pdf.Rect(300 if y>850 and ar else 32,y,870 if y>850 and not ar else 1168,y+49),f'<div dir="{"rtl" if ar else "ltr"}">{text}</div>',css=style,archive=pdf.Archive(str(src/'assets/fonts')))
  line(46,title,26,True);line(95,hint,17)
  page.insert_image(pdf.Rect(32,144,1168,842),filename=str(src/'docs/screens'/f'v21-{key}-{langcode}.png'))
  line(855,'بيانات تجريبية     •     اضغط هنا لفتح فهرس صور الإصدار السابق' if ar else 'Simulated readings     /     Open the previous 2.0 gallery index',14)
  page.insert_text((32 if ar else 1000,880),'PenLab Web  /  Open',fontname='hebo',fontsize=14,color=(.37,.9,.8))
 doc.insert_pdf(old,links=False)
 for j,original in enumerate(old):
  for link in original.get_links():
   if link.get('page') is not None:
    target=int(link['page'])+(4 if isinstance(link['page'],str) else 5)
    assert 5<=target<137
    doc[j+5].insert_link({'kind':pdf.LINK_GOTO,'from':link['from'],'page':target,'to':pdf.Point(0,0)})
   elif link.get('uri'):
    doc[j+5].insert_link({'kind':pdf.LINK_URI,'from':link['from'],'uri':link['uri']})
 for i in range(5):
  page=doc[i]
  page.insert_link({'kind':pdf.LINK_GOTO,'from':pdf.Rect(300 if ar else 32,850,1168 if ar else 860,904),'page':5,'to':pdf.Point(0,0)})
  page.insert_link({'kind':pdf.LINK_URI,'from':pdf.Rect(32 if ar else 980,850,225 if ar else 1168,904),'uri':'https://mohamedsaid5.github.io/DGtizers-PenLab/'})
 doc.set_toc(toc+[[level,label,page+5] for level,label,page in old.get_toc()])
 doc.set_metadata({'title':'PenLab 2.1.0 Beta | '+lang,'author':'Glitch'})
 path=out/f'PenLab-2.1-Gallery-{lang}.pdf'
 doc.subset_fonts()
 doc.save(path,deflate=True,garbage=3)
 with pdf.open(path) as check:
  assert len(check)==137 and len(check[5].get_links())==12 and len(check[0].get_links())==2
  print(path,len(check),'pages')
