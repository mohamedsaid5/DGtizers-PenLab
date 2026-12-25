// Rebuild the multiresolution PenLab app icon with Qt5Gui.
#include <QtCore>
#include <QPainter>
#include <QPainterPath>
int main(){
    QList<QByteArray> images;
    const QList<int> sizes{16,20,24,32,40,48,64,96,128,256};
    for(int size:sizes){
        QImage img(size,size,QImage::Format_ARGB32_Premultiplied);img.fill(Qt::transparent);
        QPainter p(&img);p.setRenderHint(QPainter::Antialiasing);
        p.scale(size/64.,size/64.);
        p.setBrush(QColor("#5964ce"));p.setPen(Qt::NoPen);
        p.drawRoundedRect(QRectF(1,1,62,62),16,16);
        p.setBrush(Qt::white);
        QPainterPath nib;
        nib.moveTo(12,49);nib.lineTo(18,25);nib.lineTo(34,17);nib.lineTo(47,30);
        nib.lineTo(39,46);nib.lineTo(15,52);nib.lineTo(29,38);
        nib.arcTo(QRectF(25,29,10,10),250,325);nib.lineTo(12,49);
        p.drawPath(nib);
        p.setPen(QPen(QColor("#cfd5ff"),6,Qt::SolidLine,Qt::RoundCap));
        p.drawLine(QPointF(40,12),QPointF(52,24));p.end();
        QBuffer buffer;buffer.open(QIODevice::WriteOnly);if(!img.save(&buffer,"PNG"))return 1;images<<buffer.data();
    }
    QFile file("assets/studio.ico");if(!file.open(QIODevice::WriteOnly))return 2;
    QDataStream out(&file);out.setByteOrder(QDataStream::LittleEndian);
    out<<quint16(0)<<quint16(1)<<quint16(sizes.size());
    int offset=6+16*sizes.size();
    for(int i=0;i<sizes.size();++i){
        out<<quint8(sizes[i])<<quint8(sizes[i])<<quint16(0)<<quint16(1)<<quint16(32)
           <<quint32(images[i].size())<<quint32(offset);
        offset+=images[i].size();
    }
    for(const auto &img:images)file.write(img);
    return 0;
}
