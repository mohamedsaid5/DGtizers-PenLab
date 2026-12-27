#pragma once
// Ordered field instructions. The counter always comes from Trial, never from a click.
namespace inspection {
inline S prepare(int i){
    switch(i){
    case Activation:return L("Rest your hand. Hold the tip just above the middle.","اسند إيدك وخلي السن فوق منتصف السطح.");
    case Release:return L("Keep the pen within hover range after each lift.","خلي القلم قريب من السطح بعد كل رفعة.");
    case Spike:return L("Choose comfortable pressure. Keep your speed even.","اختار ضغط مريح وثبّت سرعة إيدك.");
    case Ramp:return L("Begin at the left with the lightest touch.","ابدأ من الشمال بأخف لمسة.");
    case Hover:return L("Rest your wrist. Align the nib over the target.","ثبّت رسغك وحاذي السن فوق الهدف.");
    case Ghost:return L("Lift the nib slightly. Keep your hand off the tablet.","ارفع السن مسافة صغيرة وابعد كفك عن السطح.");
    case Edge:return L("Use F11. Follow the active area, not the plastic frame.","اضغط F11 واتبع حدود المساحة الحساسة جوه الإطار.");
    case Slow:return L("Place the pen at the left end of the guide.","حط السن على بداية الخط ناحية الشمال.");
    case Fast:return L("Start at the first dot. Use more than a third of the width.","ابدأ من أول نقطة واستخدم أكتر من تلت العرض.");
    case Bounce:return L("Choose one physical tablet key with a known position.","اختار زر على جسم التابلت مكانه معروف.");
    case Freeze:return L("Keep light contact. Draw loops without lifting.","المس بخفة وارسم دواير من غير ما ترفع السن.");
    case Rubber:return L("Flip a pen with a rear eraser. Release the side buttons.","اقلب قلم فيه استيكة خلفية وسيب الأزرار الجانبية.");
    default:return {};
    }
}
inline S meaning(int i,bool flagged){
    if(flagged){
        if(i==Ghost)return L("Unexpected contact. Repeat with the nib clear of the surface.","وصل تلامس. أعد الاختبار والسن بعيد عن السطح.");
        if(i==Bounce)return L("Rapid repeats. Try the same key slowly again.","اتسجل تكرار سريع. جرّب نفس الزر ببطء.");
        if(i==Release)return L("Residual pressure. Check the nib and retest.","الضغط ما رجعش للصفر فورًا. راجع السن وجرّب تاني.");
        if(i==Spike||i==Ramp)return L("Uneven pressure. Repeat with a steady hand, then compare pens.","الضغط متغير. كرر بإيد ثابتة وقارن بقلم تاني.");
        return L("Timing gaps detected. Repeat the path, then check USB.","في فجوات زمنية. كرّر المسار وبعدها افحص USB.");
    }
    switch(i){
    case Activation:return L("Compare first-contact values on the same input source.","قارن قيم أول لمسة على نفس مصدر القلم.");
    case Hover:return L("Compare drift with your wrist supported.","قارن نسبة الحركة بعد تثبيت الرسغ.");
    case Rubber:return L("Check the range. Repeat with varied pressure if it stayed flat.","راجع المدى. لو ثابت كرّر بضغط متغيّر.");
    case Edge:return L("All four edges reported. Check the full grid next.","وصلت الحواف الأربعة. جرّب الشبكة كاملة.");
    default:return L("Target reached. Review readings or continue.","الهدف اكتمل. راجع القياس أو كمّل.");
    }
}
inline S progressText(const Trial &t){
    return QChar(0x2066)+(t.goal==5000?num(t.value/1000.,1)+" / 5 s":n(qMin(t.value,t.goal))+" / "+n(t.goal))+QChar(0x2069);
}
inline QStringList diagnosticSteps(){
    return {
      L("1  Choose the first open test.   2  Follow the live steps.   3  Return here to check the evidence.",
        "١  ابدأ بأول اختبار ناقص.   ٢  اتبع الخطوات المباشرة.   ٣  ارجع هنا وراجع اللي اتسجّل."),
      L("1  Choose a coordinate source.   2  Point at a cell.   3  Retest gray or flagged areas.",
        "١  اختار مصدر الإحداثيات.   ٢  قف على خانة.   ٣  أعد فحص الرمادي أو الخانات المعلّمة."),
      L("1  Trace both ways with A.   2  Repeat with a compatible B.   3  Compare recurring cells.",
        "١  ارسم في الاتجاهين بالقلم أ.   ٢  كرر بقلم متوافق ب.   ٣  قارن الخانات المتكررة."),
      L("1  Choose an exercise.   2  Follow the live goal.   3  Review or retry before continuing.",
        "١  اختار تجربة.   ٢  اتبع الهدف المباشر.   ٣  راجع النتيجة أو أعد المحاولة قبل المتابعة."),
      L("1  Select your exact model.   2  Check available signals.   3  Test unconfirmed controls.",
        "١  اختار الموديل بالضبط.   ٢  راجع الإشارات المتاحة.   ٣  اختبر العناصر غير المؤكدة."),
      L("1  Describe the fault.   2  Record the checks.   3  Save the service decision.",
        "١  اكتب وصف المشكلة.   ٢  سجّل الاختبارات.   ٣  احفظ قرار الصيانة."),
      L("1  Review events by time.   2  Match them to your actions.   3  Repeat the affected test.",
        "١  راجع توقيت الأحداث.   ٢  طابقه مع حركتك.   ٣  كرّر الاختبار المتأثر.")
    };
}
}
