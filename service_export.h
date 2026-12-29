#pragma once
namespace serviceExport {
// QR Version 1-L, numeric mode, fixed mask 0, 4-module quiet zone.
// Payload is the numeric report ID only. Unsupported old IDs stay text.
inline QImage code(const S &id){
    if(!QRegularExpression("^[0-9]{1,41}$").match(id).hasMatch())return {};
    QVector<int> bits;
    auto push=[&](int value,int count){for(int i=count-1;i>=0;--i)bits<<((value>>i)&1);};
    push(1,4);push(id.size(),10);
    for(int i=0;i<id.size();i+=3){
        auto g=id.mid(i,3);push(g.toInt(),g.size()*3+1);
    }
    push(0,qMin(4,152-bits.size()));while(bits.size()%8)bits<<0;
    bool pad=true;while(bits.size()<152){push(pad?236:17,8);pad=!pad;}
    int ecc[7]={},gen[]={127,122,154,164,11,68,117};
    auto mul=[](int x,int y){int z=0;for(;y;y>>=1){if(y&1)z^=x;x=(x<<1)^((x&128)?0x11d:0);}return z;};
    for(int k=0;k<19;++k){
        int x=0;for(int j=0;j<8;++j)x=2*x+bits[k*8+j];x^=ecc[0];
        for(int j=0;j<7;++j)ecc[j]=(j==6?0:ecc[j+1])^mul(x,gen[j]);
    }
    for(int byte:ecc)push(byte,8);
    int g[21][21];for(auto &row:g)std::fill(row,row+21,-1);
    auto finder=[&](int x,int y){
        for(int v=-4;v<=4;++v)for(int u=-4;u<=4;++u){
            if(x+u<0||x+u>20||y+v<0||y+v>20)continue;
            int r=qMax(qAbs(v),qAbs(u));g[y+v][x+u]=r==3||r<=1;
        }
    };
    finder(3,3);finder(17,3);finder(3,17);
    for(int i=8;i<13;++i)g[i][6]=g[6][i]=!(i%2);
    auto bit=[](int i){return (0x77c4>>i)&1;};
    for(int i=0;i<=5;++i)g[i][8]=bit(i);
    g[7][8]=bit(6);g[8][8]=bit(7);g[8][7]=bit(8);
    for(int i=9;i<15;++i)g[8][14-i]=bit(i);
    for(int i=0;i<8;++i)g[8][20-i]=bit(i);
    for(int i=8;i<15;++i)g[6+i][8]=bit(i);
    g[13][8]=1;int pos=0;bool up=true;
    for(int edge=20;edge>0;edge-=2){
        if(edge==6)--edge;
        for(int j=0;j<21;++j)for(int x=edge;x>=edge-1;--x){
            int y=up?20-j:j;if(g[y][x]!=-1)continue;
            if(pos>=bits.size())return {};
            g[y][x]=bits[pos++]^int((x+y)%2==0);
        }
        up=!up;
    }
    if(pos!=208)return {};
    QImage out(232,232,QImage::Format_RGB32);out.fill(Qt::white);QPainter p(&out);
    for(int y=0;y<21;y++)for(int x=0;x<21;x++)if(g[y][x])p.fillRect(32+x*8,32+y*8,8,8,Qt::black);
    p.end();return out;
}
inline QByteArray zip(const QMap<QByteArray,QByteArray>&files){
    QByteArray bytes,central;
    auto u16=[](unsigned u){QByteArray b;b.append(char(u));b.append(char(u>>8));return b;};
    auto u32=[&](unsigned u){return u16(u)+u16(u>>16);};
    for(auto key:files.keys()){
        auto body=files.value(key);
        uint crc=0xffffffffu;for(unsigned char c:body){crc^=c;for(int i=0;i<8;i++)crc=(crc>>1)^((crc&1)?0xedb88320u:0u);}
        auto h=u16(20)+u16(0)+u16(0)+u16(0)+u16(33)+u32(~crc)+u32(body.size())+u32(body.size())+u16(key.size())+u16(0);
        central+=u32(0x02014b50)+u16(20)+h+QByteArray(10,0)+u32(bytes.size())+key;
        bytes+=u32(0x04034b50)+h+key+body;
    }
    return bytes+central+u32(0x06054b50)+u32(0)+u16(files.size())+u16(files.size())+u32(central.size())+u32(bytes.size())+u16(0);
}
inline QStringList row(Obj o){
    auto s=o.value("service").toObject();
    auto f=[&](S k){return o.value(k).toVariant().toString();};
    return {f("id"),f("date"),s["case"].toString(),s["technician"].toString(),f("model"),f("serial"),s["labelSerial"].toString(),
        f("result"),f("source"),f("maximum"),f("peak"),f("rate"),f("gaps"),s["complaint"].toString(),s["action"].toString()};
}
inline QByteArray sheet(const QVector<Obj> &rows,bool excel,const S &company={}){
    QByteArray data;
    if(excel)data=R"(<worksheet xmlns="http://schemas.openxmlformats.org/spreadsheetml/2006/main"><sheetViews><sheetView workbookViewId="0"><pane ySplit="1" topLeftCell="A2" state="frozen"/></sheetView></sheetViews><cols><col min="1" max="16" width="25" customWidth="1"/></cols><sheetData>)";
    else data=QByteArray::fromHex("efbbbf");
    int pos=0;
    auto write=[&](QStringList fields){
        ++pos;if(excel)data+="<row r=\""+QByteArray::number(pos)+"\">";
        int i=0;
        for(auto f:fields){
            f.remove(QRegularExpression("[\\x00-\\x08\\x0b\\x0c\\x0e-\\x1f]"));
            if(excel){
                data+="<c r=\""+QByteArray(1,char('A'+i))+QByteArray::number(pos)+"\" t=\"inlineStr\"><is><t xml:space=\"preserve\">"+f.toHtmlEscaped().toUtf8()+"</t></is></c>";
            }else{
                if(i)data+=",";
                if(QRegularExpression("^\\s*[=+@-]").match(f).hasMatch())f.prepend("'");
                data+="\""+f.replace("\"","\"\"").toUtf8()+"\"";
            }
            ++i;
        }
        data+=excel?"</row>":"\r\n";
    };
    QStringList headings={"Test ID","Date","Ticket","Technician","Model","Unverified serial","Label serial","Result","Source","Maximum","Peak","Hz","Gaps","Complaint","Action"};
    if(!company.isEmpty())headings<<"Company";
    write(headings);
    for(auto obj:rows){
        auto cells=row(obj);
        if(!company.isEmpty())cells<<company;
        write(cells);
    }
    if(!excel)return data;
    data+="</sheetData><autoFilter ref=\"A1:";
    data+=company.isEmpty()?"O":"P";
    data+=QByteArray::number(pos)+"\"/></worksheet>";
    return zip({
        {"[Content_Types].xml",R"(<Types xmlns="http://schemas.openxmlformats.org/package/2006/content-types"><Default Extension="rels" ContentType="application/vnd.openxmlformats-package.relationships+xml"/><Default Extension="xml" ContentType="application/xml"/><Override PartName="/xl/workbook.xml" ContentType="application/vnd.openxmlformats-officedocument.spreadsheetml.sheet.main+xml"/><Override PartName="/xl/worksheets/sheet1.xml" ContentType="application/vnd.openxmlformats-officedocument.spreadsheetml.worksheet+xml"/></Types>)"},
        {"_rels/.rels",R"(<Relationships xmlns="http://schemas.openxmlformats.org/package/2006/relationships"><Relationship Id="rId1" Type="http://schemas.openxmlformats.org/officeDocument/2006/relationships/officeDocument" Target="xl/workbook.xml"/></Relationships>)"},
        {"xl/workbook.xml",R"(<workbook xmlns="http://schemas.openxmlformats.org/spreadsheetml/2006/main" xmlns:r="http://schemas.openxmlformats.org/officeDocument/2006/relationships"><sheets><sheet name="PenLab" sheetId="1" r:id="rId1"/></sheets></workbook>)"},
        {"xl/_rels/workbook.xml.rels",R"(<Relationships xmlns="http://schemas.openxmlformats.org/package/2006/relationships"><Relationship Id="rId1" Type="http://schemas.openxmlformats.org/officeDocument/2006/relationships/worksheet" Target="worksheets/sheet1.xml"/></Relationships>)"},
        {"xl/worksheets/sheet1.xml",data}});
}
}
