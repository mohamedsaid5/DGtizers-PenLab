/********************************************************************************
** Form generated from reading UI file 'test_guide.ui'
**
** Created by: Qt User Interface Compiler version 5.15.15
**
** WARNING! All changes made in this file will be lost when recompiling UI file!
********************************************************************************/

#ifndef TEST_GUIDE_H
#define TEST_GUIDE_H

#include <QtCore/QVariant>
#include <QtWidgets/QApplication>
#include <QtWidgets/QHBoxLayout>
#include <QtWidgets/QLabel>
#include <QtWidgets/QProgressBar>
#include <QtWidgets/QPushButton>
#include <QtWidgets/QVBoxLayout>
#include <QtWidgets/QWidget>

QT_BEGIN_NAMESPACE

class Ui_TestGuide
{
public:
    QHBoxLayout *guideLayout;
    QVBoxLayout *readout;
    QLabel *guideText;
    QProgressBar *guideProgress;
    QPushButton *tryAgain;
    QPushButton *advance;

    void setupUi(QWidget *TestGuide)
    {
        if (TestGuide->objectName().isEmpty())
            TestGuide->setObjectName(QString::fromUtf8("TestGuide"));
        TestGuide->resize(570, 56);
        TestGuide->setMinimumSize(QSize(0, 50));
        guideLayout = new QHBoxLayout(TestGuide);
        guideLayout->setSpacing(8);
        guideLayout->setObjectName(QString::fromUtf8("guideLayout"));
        guideLayout->setContentsMargins(1, 2, 1, 2);
        readout = new QVBoxLayout();
        readout->setSpacing(4);
        readout->setObjectName(QString::fromUtf8("readout"));
        guideText = new QLabel(TestGuide);
        guideText->setObjectName(QString::fromUtf8("guideText"));
        QSizePolicy sizePolicy(QSizePolicy::Ignored, QSizePolicy::Expanding);
        sizePolicy.setHorizontalStretch(1);
        sizePolicy.setVerticalStretch(0);
        sizePolicy.setHeightForWidth(guideText->sizePolicy().hasHeightForWidth());
        guideText->setSizePolicy(sizePolicy);
        guideText->setTextFormat(Qt::PlainText);
        guideText->setWordWrap(true);

        readout->addWidget(guideText);

        guideProgress = new QProgressBar(TestGuide);
        guideProgress->setObjectName(QString::fromUtf8("guideProgress"));
        QSizePolicy sizePolicy1(QSizePolicy::Ignored, QSizePolicy::Fixed);
        sizePolicy1.setHorizontalStretch(1);
        sizePolicy1.setVerticalStretch(0);
        sizePolicy1.setHeightForWidth(guideProgress->sizePolicy().hasHeightForWidth());
        guideProgress->setSizePolicy(sizePolicy1);
        guideProgress->setMinimumSize(QSize(1, 5));
        guideProgress->setMaximumSize(QSize(16777215, 5));
        guideProgress->setValue(0);
        guideProgress->setTextVisible(false);

        readout->addWidget(guideProgress);


        guideLayout->addLayout(readout);

        tryAgain = new QPushButton(TestGuide);
        tryAgain->setObjectName(QString::fromUtf8("tryAgain"));
        tryAgain->setMinimumSize(QSize(34, 34));
        tryAgain->setMaximumSize(QSize(34, 34));
        tryAgain->setAutoDefault(false);

        guideLayout->addWidget(tryAgain);

        advance = new QPushButton(TestGuide);
        advance->setObjectName(QString::fromUtf8("advance"));
        advance->setMinimumSize(QSize(76, 34));
        advance->setAutoDefault(false);

        guideLayout->addWidget(advance);


        retranslateUi(TestGuide);
    } // setupUi

    void retranslateUi(QWidget *TestGuide)
    {
        (void)TestGuide;
    } // retranslateUi

};

namespace Ui {
    class TestGuide: public Ui_TestGuide {};
} // namespace Ui

QT_END_NAMESPACE

#endif // TEST_GUIDE_H
