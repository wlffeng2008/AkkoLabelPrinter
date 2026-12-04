#include "mainwindow.h"
#include "ui_mainwindow.h"

#include <QTimer>
#include <QLabel>
#include <QWindow>
#include <QCheckBox>
#include <QMessageBox>
#include <QDateTime>
#include <QSpacerItem>
#include "DialogKeyboard.h"

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);
    Qt::WindowFlags f = this->windowFlags();
    f |= Qt::MSWindowsFixedSizeDialogHint;
    this->setWindowFlags(f);
    this->setFixedSize(1200,700);

    DialogKeyboard dlg;
    dlg.exec();
    exit(0);
    return;

    QString strTitle = QString("简易标签打印 - V1.36 (Build: %1) - by QT%2 [正式版]").arg(__TIMESTAMP__, QT_VERSION_STR);
    setWindowTitle( strTitle );

    QString strText("使用方法和技巧：单击标签，按上下左右键可移动，＋－键可放大缩小，同时按住Ctrl键可整体控制全部标签；Delete键删除标签。Ctrl+S：快速保存模板！");
    QLabel *pLabelTip = new QLabel(strText,this);
    pLabelTip->setStyleSheet("QLabel{ padding-left:10px; color:blue; }");
    ui->statusbar->addWidget(pLabelTip);

    QLabel *pLabelTime = new QLabel(strText,this);
    pLabelTime->setStyleSheet("QLabel{ padding-left:10px;color:blue; font-weight: bold;}");
    ui->statusbar->addWidget(pLabelTime);

    QCheckBox *pCheck = new QCheckBox("ON TOP",this);
    ui->statusbar->addWidget(pCheck);

    connect(pCheck,&QCheckBox::toggled,this,[=](bool checked){
        QWindow *pWin = windowHandle();
        if(checked)
            pWin->setFlags(pWin->flags() | Qt::WindowStaysOnTopHint);
        else
            pWin->setFlags(pWin->flags() & ~Qt::WindowStaysOnTopHint);
        show();
    });

    QTimer *pTimerFlash = new QTimer(this);
    connect(pTimerFlash,&QTimer::timeout,this,[=]{
        static int nCount = 0;
        pLabelTip->setStyleSheet(QString("QLabel{padding-left:10px;color:%1;}").arg(nCount++ %2 ? "blue" : "black"));
        pLabelTime->setText(QDateTime::currentDateTime().toString("yyyy-MM-dd hh:mm:ss"));
    });

    pTimerFlash->start(1000);

    QTimer::singleShot(1000,this,[=]{
        ui->frameR->BindLabelView(ui->frameL);
        this->setFixedSize(1200,700);
        // setMinimumSize(0, 0);
        // setMaximumSize(QWIDGETSIZE_MAX, QWIDGETSIZE_MAX);

        // // setMinimumWidth(0);
        // // setMaximumWidth(QWIDGETSIZE_MAX);
        // // setMinimumHeight(0);
        // // setMaximumHeight(QWIDGETSIZE_MAX);

        // Qt::WindowFlags f = this->windowFlags();
        // f &= ~Qt::MSWindowsFixedSizeDialogHint;
        // f |= Qt::WindowMaximizeButtonHint;
        // this->setWindowFlags(f);
        // this->show();
        // setWindowState(windowState());
        // layout()->setSizeConstraint(QLayout::SetDefaultConstraint);
    });
}

MainWindow::~MainWindow()
{
    delete ui;
}

void MainWindow::resizeEvent(QResizeEvent *event)
{
    qDebug() << "MainWindow::resizeEvent";
    QMainWindow::resizeEvent(event);
}

void MainWindow::closeEvent(QCloseEvent *event)
{
    ui->frameL->Save();
    if(QMessageBox::question(this, tr("提示"), tr("确定要退出标签打印程序吗？")) != QMessageBox::Yes)
    {
        event->ignore();
        return;
    }
    QMainWindow::closeEvent(event);
}
