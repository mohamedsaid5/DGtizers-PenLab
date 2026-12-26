#ifdef TEST_LAB
#include "tests/lab.inc"
#endif
int main(int argc, char **argv) {
#ifdef Q_OS_WIN
    if(argc==2 && QByteArray(argv[1])=="--xppen-controls"){
        QCoreApplication workerApp(argc,argv);
        return xpsdk::worker::run();
    }
#endif
    QApplication::setAttribute(Qt::AA_EnableHighDpiScaling);
    QApplication::setAttribute(Qt::AA_UseHighDpiPixmaps);
#if QT_VERSION >= QT_VERSION_CHECK(5, 14, 0)
    QGuiApplication::setHighDpiScaleFactorRoundingPolicy(Qt::HighDpiScaleFactorRoundingPolicy::PassThrough);
#endif
    QApplication app(argc, argv);
    app.setApplicationName("PenLab Beta");
    app.setApplicationVersion("1.3.0-beta");
    app.setOrganizationName("DGtizers");
    app.setStyle(QStyleFactory::create("Fusion"));
    QPixmapCache::setCacheLimit(62000);
    assets = QCoreApplication::applicationDirPath() + "/assets";
    storeDir = QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation);
#ifdef TEST_LAB
    demo = true;
    QTemporaryDir temp;
    if (!temp.isValid())
        return 3;
    storeDir = temp.path();
    assets = QDir::currentPath() + "/assets";
#endif
    if (!QDir().mkpath(storeDir))
        return 2;
    QLockFile lock(path("open.lock"));
    if (!lock.tryLock(50)) {
        QMessageBox::information(nullptr, "PenLab 1.3.0 Beta", "PenLab is already running for this Windows account.");
        return 0;
    }
    if (json(assets + "/data/models.json").array().size() != 238 ||
        json(assets + "/specs.json").array().size() != 238 ||
        json(assets + "/coords.json").object().size() < 159 || artwork(assets + "/data/0.jpg").isNull()) {
        QMessageBox::critical(nullptr, "PenLab 1.3.0 Beta", "Cannot read the catalog. Install the complete package.");
        return 2;
    }
    Lab lab;
    lab.show();
#ifdef TEST_LAB
    return labTest(lab);
#else
    return app.exec();
#endif
}
