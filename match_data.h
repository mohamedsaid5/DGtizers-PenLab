#pragma once
// Read the exact catalog and guide used by the Android WebView.
// Only stable brand/name pairs from the curated bridge can select test profiles.
namespace matchdata {
static S key(const S &brand,const S &name){return brand+QChar(31)+name;}
static bool valid(S text){return !text.trimmed().isEmpty()&&text.size()<=180&&!text.contains(QChar(31));}
static Obj read(const S &dir,QSet<int> *pictures=nullptr){
    auto pairs=json(dir+"/catalog.json").array();auto guide=json(dir+"/guide.json").object();
    if(pairs.isEmpty()||pairs.size()>12000||guide["cues"].toArray().isEmpty())return {};
    QVector<Obj> records[2];QMap<S,int> ids[2];QSet<S> unique,negative;
    QSet<int> images;
    auto add=[&](Obj o,int kind)->int{
        auto brand=o["brand"].toString(),name=o[kind?"pen":"device"].toString();
        if(!valid(brand)||!valid(name))return -1;
        S k=key(brand,name);
        if(ids[kind].contains(k))return ids[kind][k];
        auto pic=o[kind?"penPhoto":"photo"];
        if(!pic.isNull()&&!pic.isUndefined()&&(pic.toInt(-1)<0||pic.toInt()>9999999))return -1;
        Arr urls;if(pic.isDouble()){urls.append(pic);images.insert(pic.toInt());}
        if(kind&&urls.isEmpty())return -1;
        Obj item{{"brand",brand},{"name",name},{"photos",urls},{"code",o[kind?"penCode":"code"].toString()},
                 {"aliases",o[kind?"penAliases":"aliases"].toArray()}};
        int id=records[kind].size();ids[kind][k]=id;records[kind].append(item);return id;
    };
    for(auto value:guide["negative"].toArray()){
        auto o=value.toObject();negative.insert(key(key(o["brand"].toString(),o["device"].toString()),o["pen"].toString()));
    }
    for(auto value:pairs){
        auto o=value.toObject();int d=add(o,0),p=add(o,1);
        if(d<0||p<0)return {};
        S k=key(key(o["brand"].toString(),o["device"].toString()),o["pen"].toString());
        if(unique.contains(k)||negative.contains(k))return {};
        unique.insert(k);
        auto links=records[0][d]["links"].toArray();
        links.append(Obj{{"pen",p},{"ar",o["note"].toString().left(800)},{"en",o["noteEn"].toString().left(800)},{"seller",o["seller"].toBool()}});
        records[0][d]["links"]=links;
    }
    for(auto field:{"cues","photos"}){
        for(auto value:guide[field].toArray()){
            auto o=value.toObject();int i=ids[1].value(key(o["brand"].toString(),o["pen"].toString()),-1);
            if(i<0)return {};
            auto &p=records[1][i];
            if(S(field)=="photos"){
                int id=o["id"].toInt(-1);if(id<0||id>9999999)return {};
                auto views=p["photos"].toArray();views.append(id);p["photos"]=views;images.insert(id);
            }else{
                p["traits"]=o["traits"].toArray();p["ar"]=o["ar"].toString().left(900);p["en"]=o["en"].toString().left(900);
            }
        }
    }
    Arr pens,devices;
    for(auto p:records[1]){if(p["ar"].toString().isEmpty()||p["en"].toString().isEmpty())return {};pens.append(p);}
    for(auto d:records[0])devices.append(d);
    auto bridge=json(assets+"/gallery/catalog.json").object();
    auto original=bridge["devices"].toArray();Obj mapped;auto local=bridge["desktop"].toObject();
    for(auto it=local.begin();it!=local.end();++it){
        auto old=original.at(it.value().toInt()).toObject();
        int id=ids[0].value(key(old["brand"].toString(),old["name"].toString()),-1);
        if(id>=0)mapped.insert(it.key(),id);
    }
    if(pictures)*pictures=images;
    return {{"desktop",mapped},{"devices",devices},{"pens",pens}};
}
static S current(){
    auto id=json(path("match-active.json")).object()["id"].toString();
    return QRegularExpression("^[a-f0-9]{32}$").match(id).hasMatch()?path("Match-"+id):S();
}
static Obj load(S &folder){
    folder=current();
    if(!folder.isEmpty()){
        auto o=read(folder);if(!o.isEmpty())return o;
    }
    folder.clear();return read(assets+"/match");
}
// Stage data only. No executable code or scripts are read from a selected folder.
static bool install(const S &source){
    auto dir=source+(QFile::exists(source+"/web/guide.json")?"/web":"");
    QSet<int> photos;
    if(read(dir,&photos).isEmpty()||photos.size()>5000)return false;
    const S id=fileId(),dest=path("Match-"+id);
    if(!QDir().mkpath(dest+"/images"))return false;
    auto fail=[&]{QDir(dest).removeRecursively();return false;};
    for(S name:{"catalog.json","guide.json"})if(!QFile::copy(dir+"/"+name,dest+"/"+name))return fail();
    qint64 total=0;
    for(int i:photos){
        S file="/images/"+n(i)+".jpg";QFileInfo f(dir+file);
        total+=f.size();
        if(f.isSymLink()||!f.isFile()||f.size()>16000000||total>512000000||!QFile::copy(f.filePath(),dest+file))return fail();
        QImageReader reader(dest+file,"jpeg");reader.setAutoDetectImageFormat(false);auto size=reader.size();
        if(size.isEmpty()||size.width()>6000||size.height()>6000||size.width()*size.height()>20000000)return fail();
        reader.setScaledSize(size.scaled(40,40,Qt::KeepAspectRatio));if(reader.read().isNull())return fail();
    }
    QSet<int> check;
    if(read(dest,&check).isEmpty()||check!=photos||!put(path("match-active.json"),Obj{{"id",id}}))return fail();
    return true;
}
}
