#pragma once
#include <QDir>
#include <QJsonObject>
#include <QSettings>
#include <QStandardPaths>
#include <QString>

namespace branding {
// The visible service identity belongs to this workstation's settings.
// A rename never changes the storage directory or the product's identity.
inline QString company;
inline QString clean(QString value) {
    // Use a single line in native titles, reports and spreadsheet cells.
    return value.simplified().left(64);
}
inline void load(const QSettings &settings) {
    company=clean(settings.value("serviceBrand").toString());
}
inline QString title(const QString &product="PenLab") {
    return company.isEmpty()?product:product+"   •   "+company;
}
inline void stamp(QJsonObject &record) {
    if(!company.isEmpty())record["company"]=company;
}
// Existing installations reuse the exact data directory and single-instance
// lock from earlier Betas. The previous publisher is only a migration key.
inline QString previousPublisher(){return QStringLiteral("DGtizers");}
inline QString dataDirectory(const QString &fresh) {
    QDir root(fresh);
    // The neutral application path ends in the application name.
    const QString prior=QDir::cleanPath(fresh+"/../"+previousPublisher()+"/"+root.dirName());
    return !QDir(fresh).exists()&&QDir(prior).exists()?prior:fresh;
}
}
