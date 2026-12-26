#include "DialogKeyboard.h"
#include "qglobal.h"
#include "qgraphicsitem.h"
#include "ui_DialogKeyboard.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QKeyEvent>
#include <QTimer>
#include <QDir>
#include <QFileDialog>
#include <QFontDialog>
#include <QMessageBox>
#include <QWindow>
#include <QMenu>
#include <QAction>

#include <DialogHidReview.h>

struct KeyMapItem
{
    const char* name;
    int hidUsageId;
    int ps2ScanCode;
};

// US QWERTY 104键盘完整普通按键表（不含Modifier修饰键）
const KeyMapItem g_keyTable[] = {
    // --------------------Esc 功能键区 F1~F12    0行--------------------
    { "Esc",          41,     1 },
    { "F1",           58,    59 },
    { "F2",           59,    60 },
    { "F3",           60,    61 },
    { "F4",           61,    62 },
    { "F5",           62,    63 },
    { "F6",           63,    64 },
    { "F7",           64,    65 },
    { "F8",           65,    66 },
    { "F9",           66,    67 },
    { "F10",          67,    68 },
    { "F11",          68,    87 },
    { "F12",          69,    88 },
    { "PtrSc",        70, 57436 },
    { "ScrLk",        71,    70 },
    { "Pause",        72,    69 },

    { "Calc",        146,     0 }, //多媒体键
    { "VOLx",        235,     0 },
    { "VOL-",        233,     0 },
    { "VOL+",        234,     0 },

    // -------------------- 数字行   1行--------------------
    { "` ~",          53,    41 },
    { "1 !",          30,     2 },
    { "2 @",          31,     3 },
    { "3 #",          32,     4 },
    { "4 $",          33,     5 },
    { "5 %",          34,     6 },
    { "6 ^",          35,     7 },
    { "7 &",          36,     8 },
    { "8 *",          37,     9 },
    { "9 (",          38,    10 },
    { "0 )",          39,    11 },
    { "- _",          45,    12 },
    { "= +",          46,    13 },
    { "BackSpace",    42,    14 },
    { "Insert",       73, 57426 },
    { "Home",         74, 57415 },
    { "Pgup",         75, 57417 },
    { "Num Lock",     83, 57413 },
    { "/",            84, 57397 },
    { "*",            85,    55 },
    { "-",            86,    74 },

    // -------------------- Tab行 QWERTY 2行-------------------
    { "Tab",          43,    15 },
    { "Q",            20,    16 },
    { "W",            26,    17 },
    { "E",             8,    18 },
    { "R",            21,    19 },
    { "T",            23,    20 },
    { "Y",            28,    21 },
    { "U",            24,    22 },
    { "I",            12,    23 },
    { "O",            18,    24 },
    { "P",            19,    25 },
    { "[ {",          47,    26 },
    { "] }" ,         48,    27 },
    { "\\ |",         49,    43 },
    { "Delete",       76, 57427 },
    { "End",          77, 57423 },
    { "Pgdn",         78, 57425 },
    { "7",            95,    71 },
    { "8",            96,    72 },
    { "9",            97,    73 },
    { "+",            87,    78 },

    // -------------------- CapsLock ASDFG 3行 --------------------
    { "Caps-Lock",    57,    58 },
    { "A",             4,    30 },
    { "S",            22,    31 },
    { "D",             7,    32 },
    { "F",             9,    33 },
    { "G",            10,    34 },
    { "H",            11,    35 },
    { "J",            13,    36 },
    { "K",            14,    37 },
    { "L",            15,    38 },
    { "; :",          51,    39 },
    { "' \"",         52,    40 },
    { "Return",       40,    28 },
    { "4",            92,    75 },
    { "5",            93,    76 },
    { "6",            94,    77 },

    // -------------------- Shift ZXCVBNM     4行--------------------
    { "L-Shift",     225,    42 },
    { "Z",            29,    44 },
    { "X",            27,    45 },
    { "C",             6,    46 },
    { "V",            25,    47 },
    { "B",             5,    48 },
    { "N",            17,    49 },
    { "M",            16,    50 },
    { ", <",          54,    51 },
    { ". >",          55,    52 },
    { "/ ?",          56,    53 },
    { "R-Shift",     229,    54 },
    { "↑",            82, 57416 },
    { "1",            89,    79 },
    { "2",            90,    80 },
    { "3",            91,    81 },
    { "Enter",        88,   108 },

    // -------------------- Ctrl Win Alt 空格 5行--------------------
    { "L-Ctrl",      224,    29 },
    { "L-Alt",       227,    56 },
    { "L-Win",       226, 57435 },
    { "Space",        44,    57 },
    { "R-Alt",       230, 57400 },
    { "R-Win",       231, 57436 },
    { "Fn",            0,    0  },
    { "R-Ctrl",      228, 57373 },
    { "←"    ,       80, 57419 },
    { "↓",           81, 57424 },
    { "→",           79, 57421 },
    { "0",           98,    82 },
    { ".",           99,    83 },
};

const int g_keyTableCount = sizeof(g_keyTable)/sizeof(KeyMapItem);

DialogKeyboard::DialogKeyboard(QWidget *parent)
    : QDialog(parent)
    , ui(new Ui::DialogKeyboard)
{
    ui->setupUi(this);
    setWindowFlags((windowFlags()|Qt::MSWindowsFixedSizeDialogHint)  & ~Qt::WindowContextHelpButtonHint);

    m_sence = new CustomScene(this);
    ui->graphicsView->bindScence(m_sence);

    {
        m_pModel = new QStandardItemModel(this);
        m_pModel->setHorizontalHeaderLabels(QString("TEXT,HID,X,Y,W,H,RX,RY,ZIndex").split(','));
        ui->tableView->setModel(m_pModel);

        QHeaderView *pHeader = ui->tableView->horizontalHeader();
        pHeader->setDefaultAlignment(Qt::AlignLeft|Qt::AlignVCenter);
        pHeader->setSectionResizeMode(QHeaderView::Stretch);
        pHeader->setSectionResizeMode(0,QHeaderView::Fixed);
        pHeader->resizeSection(0,110);
        pHeader->setSectionResizeMode(8,QHeaderView::Fixed);
        pHeader->resizeSection(8,50);

        pDele0 = new SideValueDelegate(ui->tableView,1,this);
        pDele1 = new SideValueDelegate(ui->tableView,2,this);
        pDele2 = new SideValueDelegate(ui->tableView,3,this);
        pDele3 = new SideValueDelegate(ui->tableView,4,this);
        pDele4 = new SideValueDelegate(ui->tableView,5,this);
        pDele5 = new SideValueDelegate(ui->tableView,6,this);
        pDele6 = new SideValueDelegate(ui->tableView,7,this);
        pDele7 = new SideValueDelegate(ui->tableView,8,this);

        QTimer *pTMPick = new QTimer(this);
        connect(pTMPick,&QTimer::timeout,this,[=]{
            pTMPick->stop();

            m_sence->clearSelection();
            QModelIndexList indexes = ui->tableView->selectionModel()->selectedIndexes();
            for (const auto &idx : indexes)
            {
                int row = idx.row();
                m_nSelected = row;
                auto item = (QGraphicsItem *)m_pModel->item(row,0)->data().toInt();
                item->setSelected(true);
            }
        });
        connect(ui->tableView->selectionModel(), &QItemSelectionModel::selectionChanged, this,
            [=](const QItemSelection &selected, const QItemSelection &deselected)
            {
                Q_UNUSED(selected)
                Q_UNUSED(deselected)
                pTMPick->stop();
                pTMPick->start(40);
            });

        connect(ui->tableView,&QTableView::clicked,this,[=](const QModelIndex &index){
            m_nSelected = index.row();
        });

        connect(m_pModel,&QStandardItemModel::itemChanged,this,[=](QStandardItem *item){
            if(updating) return;
            int row = item->row();
            int col = item->column();

            QGraphicsItem *pKey = (QGraphicsItem *)m_pModel->item(row,0)->data().toInt();
            if(auto key = dynamic_cast<QGraphicsKeyItem*>(pKey))
            {
                UpdateRow(pKey);
                QString strText = m_pModel->item(row,col)->text().trimmed();
                int value = strText.toInt();
                switch(col)
                {
                case 0: key->setText(strText);  break;
                case 1: key->setHid(value);     break;
                case 2: key->setX(value);       break;
                case 3: key->setY(value);       break;
                case 4: key->setW(value);       break;
                case 5: key->setH(value);       break;
                case 6: key->setRX(value);      break;
                case 7: key->setRY(value);      break;
                case 8: key->setZIndex(value);  break;
                }
            }
        });
    }

    {
        quint8 count = getHidCount();
        for (int i=0; i<count; i++)
        {
            const hid_map *map = getHidMap(i);
            if(map != nullptr)
            {
                QString strItem = QString::asprintf("%02X[%03d] %s",map->hid_hex,map->hid_dex,map->name);
                ui->comboBoxKey->addItem(strItem);
            }
        }
        ui->comboBoxKey->setCurrentIndex(5);
    }
    connect(m_sence,&CustomScene::loadedFile,this,[=](const QString&file,int index){
        if(index != -1) m_pModel2->item(index,1)->setText(QString("%1").arg(m_sence->items().count()));
        ui->lineEditJsonFile->setText(file);
        QString strTile = QString("键盘布局编辑 - [%1]").arg(file);
        setWindowTitle(strTile);
    });
    connect(m_sence,&CustomScene::viewPosition,this,[=](const QPoint&point){
        ui->lineEditCursor->setText(QString::asprintf("xy: %d,%d",point.x(),point.y()));
    });
    connect(m_sence,&CustomScene::itemChanged,this,[=](QGraphicsItem *item){
        updating = true;
        QTimer::singleShot(100,this,[=]{ updating = false;});

        UpdateRow(item);
    });
    connect(m_sence,&CustomScene::clearSelect,this,[=](){ ui->tableView->clearSelection(); });
    connect(m_sence,&CustomScene::dragEnding,this,[=](){
        //ui->tableView->clearSelection();
        auto items = m_sence->selectedItems();
        for(auto item:std::as_const(items))
        {
            int count = m_pModel->rowCount();
            for(int i=0; i<count; i++)
            {
                QGraphicsItem *pKey = (QGraphicsItem *)m_pModel->item(i,0)->data().toInt();
                if(pKey == item)
                {
                    ui->tableView->selectRow(i);
                    ui->tableView->scrollTo(m_pModel->index(i, 0));
                    break;
                }
            }
        }
    });

    static bool clickItem = false;
    static QGraphicsItem *updateItem = nullptr;
    QTimer *pTMUpdate = new QTimer(this);
    connect(pTMUpdate,&QTimer::timeout,this,[=]{
        pTMUpdate->stop();
        updating = true;
        QTimer::singleShot(100,this,[=]{ updating = false; });

        if(clickItem)
        {
            int count = m_pModel->rowCount();
            for(int i=0; i<count; i++)
            {
                auto item = (QGraphicsItem *)m_pModel->item(i,0)->data().toInt();
                if(item == updateItem)
                {
                    ui->tableView->selectRow(i);
                    ui->tableView->scrollTo(m_pModel->index(i, 0));
                    break;
                }
            }
        }

        {
            auto item = dynamic_cast<QGraphicsKeyItem*>(updateItem);
            if(item)
            {
                m_font = item->font();
                ui->spinBoxX->setValue(item->x());
                ui->spinBoxY->setValue(item->y());
                ui->spinBoxW->setValue(item->w());
                ui->spinBoxH->setValue(item->h());
                ui->spinBoxRX->setValue(item->rx());
                ui->spinBoxRY->setValue(item->ry());
                ui->spinBoxRow->setValue(item->row());
                ui->spinBoxCol->setValue(item->col());
                ui->lineEditKeytext->setText(item->text());
            }
        }
    });

    connect(m_sence,&CustomScene::itemSelected,this,[=](QGraphicsItem *item,bool clicked){
        clickItem = clicked;
        updateItem = item;
        pTMUpdate->stop();
        pTMUpdate->start(40);
    });

    connect(ui->pushButtonFont,&QPushButton::clicked,this,[=]{
        QFontDialog fontDlg(this);
        fontDlg.setCurrentFont(m_font);
        if(fontDlg.exec() == QDialog::Accepted)
        {
            ui->graphicsView->setItemFont(fontDlg.selectedFont());
        }
    });

    connect(ui->spinBoxX,&QSpinBox::textChanged,this,[=](const QString & text){
        Q_UNUSED(text)
        if(updating) return;
        m_sence->SetValue(ui->spinBoxX->value(),0);
    });
    connect(ui->spinBoxY,&QSpinBox::textChanged,this,[=](const QString & text){
        Q_UNUSED(text)
        if(updating) return;
        m_sence->SetValue(ui->spinBoxY->value(),1);
    });
    connect(ui->spinBoxW,&QSpinBox::textChanged,this,[=](const QString & text){
        Q_UNUSED(text)
        if(updating) return;
        m_sence->SetValue(ui->spinBoxW->value(),2);
    });
    connect(ui->spinBoxH,&QSpinBox::textChanged,this,[=](const QString & text){
        Q_UNUSED(text)
        if(updating) return;
        m_sence->SetValue(ui->spinBoxH->value(),3);
    });
    connect(ui->spinBoxRX,&QSpinBox::textChanged,this,[=](const QString & text){
        Q_UNUSED(text)
        if(updating) return;
        m_sence->SetValue(ui->spinBoxRX->value(),4);
    });
    connect(ui->spinBoxRY,&QSpinBox::textChanged,this,[=](const QString & text){
        Q_UNUSED(text)
        if(updating) return;
        m_sence->SetValue(ui->spinBoxRY->value(),5);
    });
    connect(ui->spinBoxRow,&QSpinBox::textChanged,this,[=](const QString & text){
        Q_UNUSED(text)
        if(updating) return;
        m_sence->SetValue(ui->spinBoxRow->value(),6);
    });
    connect(ui->spinBoxCol,&QSpinBox::textChanged,this,[=](const QString & text){
        Q_UNUSED(text)
        if(updating) return;
        m_sence->SetValue(ui->spinBoxCol->value(),7);
    });

    connect(ui->spinBoxHGap,&QSpinBox::textChanged,this,[=](const QString & text){
        Q_UNUSED(text)
        if(updating) return;
        m_sence->setGap(ui->spinBoxHGap->value());
    });
    connect(ui->spinBoxVGap,&QSpinBox::textChanged,this,[=](const QString & text){
        Q_UNUSED(text)
        if(updating) return;
        m_sence->setGap(ui->spinBoxVGap->value(),false);
    });

    connect(ui->lineEditKeytext,&QLineEdit::textChanged,this,[=](const QString&text){
        Q_UNUSED(text)
        if(updating) return;
        m_sence->SetLastItemText(ui->lineEditKeytext->text().trimmed());
    });

    QTimer::singleShot(500,this,[=]{
        ui->frameEdit->setFixedWidth(630);
        ui->pushButtonU->setFixedSize(24,24);
        ui->pushButtonD->setFixedSize(24,24);
        ui->pushButtonL->setFixedSize(24,24);
        ui->pushButtonR->setFixedSize(24,24);
        ui->pushButtonW->setFixedSize(24,24);
        ui->pushButtonH->setFixedSize(24,24);
    });

    connect(ui->pushButtonU,&QPushButton::clicked,this,[=]{MoveGroup(0);});
    connect(ui->pushButtonD,&QPushButton::clicked,this,[=]{MoveGroup(1);});
    connect(ui->pushButtonL,&QPushButton::clicked,this,[=]{MoveGroup(2);});
    connect(ui->pushButtonR,&QPushButton::clicked,this,[=]{MoveGroup(3);});
    connect(ui->pushButtonW,&QPushButton::clicked,this,[=]{MoveGroup(9);});
    connect(ui->pushButtonH,&QPushButton::clicked,this,[=]{MoveGroup(10);});

    connect(ui->checkBoxLock,&QCheckBox::clicked,this,[=](bool checked){
        ui->graphicsView->Lock(checked);
    });

    //QImage img(200,120,QImage::Format_ARGB32);
    //img.fill(Qt::blue);

    connect(ui->pushButtonHid,&QPushButton::clicked,this,[=]{
        static DialogHidReview *pHid = new DialogHidReview(this);
        pHid->show();
    });

    connect(ui->pushButtonAdd,&QPushButton::clicked,this,[=]{
        int index = ui->comboBoxKey->currentIndex();
        auto NT0 = new QGraphicsKeyItem(g_keyTable[index].name);
        NT0->setHid(g_keyTable[index].hidUsageId);
        m_sence->addItem(NT0);
    });

    QTimer::singleShot(1000,this,[=]{ ui->pushButtonReset->click(); });

    connect(ui->pushButtonReset,&QPushButton::clicked,this,[=]{
        m_sence->clear();
        QGraphicsKeyItem *NT0 = nullptr;
        float scale = 0.4;
        int nGapX = 20 * scale;
        int nGapY = 20 * scale;
        int nKW   = 100 * scale;
        int nKY   = 100 * scale;
        int nGrpGapX=30 * scale;

        int hidIndex=0;

        int nPosX = 20;
        int nPosY = 20;
        int nBaseRx =0;
        QStringList strKeys = QString("Esc,F1,F2,F3,F4,F5,F6,F7,F8,F9,F10,F11,F12,PtrSc,ScrLk,Pause,Calc,Vx,V-,V+").split(',');
        int count = strKeys.count();
        for(int i=0; i<count; i++)
        {
            NT0 = new QGraphicsKeyItem(strKeys[i]);
            NT0->setPos(nPosX,nPosY);
            NT0->setSize(nKW,nKY);
            NT0->setRow(0);
            m_sence->addItem(NT0);
            if(i == 12) nBaseRx = NT0->rx();
            nPosX += NT0->w() + nGapX;
            if(i == 0) nPosX += NT0->w() + nGapX;
            if(i == 4 || i == 8) nPosX += NT0->w()*0.65;

            if(i == 12 || i == 15) nPosX += nGrpGapX;
            NT0->setHid(g_keyTable[hidIndex++].hidUsageId);
        }

        nPosX  = 20;
        nPosY += nKY+nGapY+5;
        strKeys = QString("~\n`,!\n1,@\n2,#\n3,$\n4,%\n5,^\n6,&\n7,*\n8,(\n9,)\n0,-\n_,+\n=,BackSpace,Insert,Home,PgUp,Num\nLock,/,*,-").split(',');
        count = strKeys.count();
        for(int i=0; i<count; i++)
        {
            NT0 = new QGraphicsKeyItem(strKeys[i]);
            NT0->setPos(nPosX,nPosY);
            NT0->setSize(nKW,nKY);
            NT0->setRow(1);
            m_sence->addItem(NT0);
            if(i==13){ NT0->setW((nKW+nGapX)*1.95); NT0->setRX(nBaseRx);}
            nPosX += NT0->w() + nGapX;

            if(i==13 || i==16) nPosX += nGrpGapX;
            NT0->setHid(g_keyTable[hidIndex++].hidUsageId);
        }

        nPosX=20;
        nPosY += nKY+nGapY;
        strKeys = QString("Tab,Q,W,E,R,T,Y,U,I,O,P,{\n[,}\n],|\n\\,Delete,End,PnDn,7\nHome,8\n↑,9\nPgUp,+").split(',');
        count = strKeys.count();
        for(int i=0; i<count; i++)
        {
            NT0 = new QGraphicsKeyItem(strKeys[i]);
            NT0->setPos(nPosX,nPosY);
            NT0->setSize(nKW,nKY);
            NT0->setRow(2);
            m_sence->addItem(NT0);
            if(i==0)  NT0->setW((nKW+nGapX)*1.30);
            if(i==13) {NT0->setW((nKW+nGapX)*1.50);NT0->setRX(nBaseRx);}
            nPosX += NT0->w() + nGapX;

            if(i==13 || i==16) nPosX += nGrpGapX;
            NT0->setHid(g_keyTable[hidIndex++].hidUsageId);
        }
        NT0->setH(nKW*2+nGapY);

        nPosX  = 20;
        nPosY += nKY+nGapY;
        strKeys = QString("Cap Lock,A,S,D,F,G,H,J,K,L,:\n;,\"\n\',Return,4\n←,5,6\n→").split(',');
        count = strKeys.count();
        for(int i=0; i<count; i++)
        {
            NT0 = new QGraphicsKeyItem(strKeys[i]);
            NT0->setPos(nPosX,nPosY);
            NT0->setSize(nKW,nKY);
            NT0->setRow(3);
            m_sence->addItem(NT0);
            if(i==0)  NT0->setW((nKW+nGapX)*1.50);
            if(i==12){ NT0->setW((nKW+nGapX)*2.30);NT0->setRX(nBaseRx);}
            nPosX += NT0->w() + nGapX;
            if(i==12) nPosX += (nKW+nGapX)*3;

            if(i==12) nPosX += nGrpGapX*2;
            NT0->setHid(g_keyTable[hidIndex++].hidUsageId);
        }

        nPosX  = 20;
        nPosY+= nKY+nGapY;
        strKeys = QString("L-Shift,Z,X,C,V,B,N,M,<\n，,>\n.,?\n/,R-Shift,↑,1\nEnd,2\n↓,3\nPgDn,Enter").split(',');
        count = strKeys.count();
        for(int i=0; i<count; i++)
        {
            NT0 = new QGraphicsKeyItem(strKeys[i]);
            NT0->setPos(nPosX,nPosY);
            NT0->setSize(nKW,nKY);
            NT0->setRow(4);
            m_sence->addItem(NT0);
            if(i==0)  NT0->setW((nKW+nGapX)*2.00);
            if(i==11) {NT0->setW((nKW+nGapX)*2.80);NT0->setRX(nBaseRx);}
            nPosX += NT0->w() + nGapX;
            if(i==11) nPosX += nKW+nGapX;
            if(i==12) nPosX += nKW+nGapX;

            if(i==11 || i==12) nPosX += nGrpGapX;
            NT0->setHid(g_keyTable[hidIndex++].hidUsageId);
        }
        NT0->setW(nKW);
        NT0->setH(nKW*2+nGapY);

        nPosX  = 20;
        nPosY+= nKY+nGapY;
        strKeys = QString("L-Ctrl,L-Win,L-Alt,Space,R-Alt,R-Win,Fn,R-Ctrl,←,↓,→,0\nInsert,Delete").split(',');
        count = strKeys.count();
        for(int i=0; i<count; i++)
        {
            NT0 = new QGraphicsKeyItem(strKeys[i]);
            NT0->setPos(nPosX,nPosY);
            NT0->setSize(nKW,nKY);            
            NT0->setRow(5);
            m_sence->addItem(NT0);
            if(i<=7 )  NT0->setW(nKW*1.50);
            if(i==3 )  NT0->setW((nKW+nGapX)*5.00);
            if(i==11)  NT0->setW(nKW*2+nGapX);
            if(i==7) NT0->setRX(nBaseRx);
            nPosX += NT0->w() + nGapX;

            if(i==7 || i==10) nPosX += nGrpGapX;
            NT0->setHid(g_keyTable[hidIndex++].hidUsageId);
        }

        m_sence->scenceReset();
    });

    connect(m_sence,&CustomScene::scenceReset,this,[=]{
        updating = true;
        pDele0->resetText();
        pDele1->resetText();
        pDele2->resetText();
        pDele3->resetText();
        pDele4->resetText();
        pDele5->resetText();
        pDele6->resetText();
        pDele7->resetText();
        m_pModel->removeRows(0,m_pModel->rowCount());
        ui->checkBoxLock->setChecked(false);
        ui->checkBoxRound->setChecked(m_sence->isVolRoundButton());
        auto items = m_sence->items();
        for(int i=items.count()-1; i >= 0; i--)
            UpdateRow(items[i]);
        // foreach (auto item, items) {
        //     UpdateRow(item);
        // }
        updating = false;
    });

    {
        m_pModel2 = new QStandardItemModel(this);
        m_pModel2->setHorizontalHeaderLabels(QString("文件名,按键数量,时间").split(','));
        ui->tableView2->setModel(m_pModel2);
        auto pHeader = ui->tableView2->horizontalHeader();
        pHeader->setDefaultAlignment(Qt::AlignLeft|Qt::AlignVCenter);
        pHeader->setSectionResizeMode(QHeaderView::Stretch);

        pHeader->setSectionResizeMode(1,QHeaderView::Fixed);
        pHeader->resizeSection(1,60);
        pHeader->setSectionResizeMode(2,QHeaderView::Fixed);
        pHeader->resizeSection(2,140);

        static QString strPath = QApplication::applicationDirPath() + "/layouts/";
        connect(ui->tableView2,&QTableView::clicked,this,[=](const QModelIndex &index){
            QString strFile0 = ui->lineEditJsonFile->text().trimmed();
            QString strFile1 = m_pModel2->item(index.row(),0)->text().trimmed();

            if(!strFile0.contains(':')) strFile0 = strPath + strFile0;
            if(!strFile1.contains(':')) strFile1 = strPath + strFile1;
            m_curFile = index.row();
            if(strFile1 != strFile0)
            {
                ui->lineEditJsonFile->setText(strFile1);
                m_sence->LoadFromJson(strFile1,m_curFile);
            }
        });

        connect(ui->pushButtonSave,&QPushButton::clicked,this,[=]{
            QString strFile = ui->lineEditJsonFile->text().trimmed();
            if(!strFile.isEmpty())
            {
                if(!strFile.contains(':'))
                    strFile = strPath + strFile;
                m_sence->SaveToJson(strFile);
            }
            {
                m_curFile = -1;
                m_pModel2->removeRows(0,m_pModel2->rowCount());
                QDir d(strPath);

                QDir::Filters filters = QDir::Files | QDir::NoDotAndDotDot | QDir::Readable;
                QStringList nameFilters;
                nameFilters << "*.json";
                QStringList fileList = d.entryList(nameFilters, filters);
                for(const QString &strFile:std::as_const(fileList))
                {
                    QJsonArray jArray;
                    QJsonObject jVer;
                    if(CustomScene::getJsonInfo(strPath+strFile,jArray,jVer))
                    {
                        QStandardItem *item0 = new QStandardItem(strFile);
                        QStandardItem *item1 = new QStandardItem(QString("%1").arg(jVer["keycount"].toInt()));
                        QStandardItem *item2 = new QStandardItem(jVer["datetime"].toString());
                        m_pModel2->appendRow({item0,item1,item2});
                    }
                }
            }
        });

        QMenu *pSubMenu = new QMenu(this);
        QAction *saveAction = new QAction("Sava As ...", this);
        QAction *loadAction = new QAction("Load ...", this);
        QAction *renameAction = new QAction("Rename ...", this);
        QAction *copy0Action = new QAction("Copy Layout", this);
        QAction *copy1Action = new QAction("Copy Keys", this);
        QAction *pasteAction = new QAction("Paste Keys", this);
        QAction *deleteAction = new QAction("Delete File", this);
        pSubMenu->addAction(saveAction);
        pSubMenu->addAction(loadAction);
        pSubMenu->addSeparator();
        pSubMenu->addAction(copy0Action);
        pSubMenu->addAction(copy1Action);
        pSubMenu->addAction(pasteAction);
        pSubMenu->addSeparator();
        pSubMenu->addAction(renameAction);
        pSubMenu->addAction(deleteAction);

        connect(saveAction, &QAction::triggered, this, [=]{
            QString strFile = QFileDialog::getSaveFileName(
                this,
                tr("选择布局文件"),
                "keyboard-layout-1234.json",
                tr("布局文件(*.json);;所有文件(*.*)")
                );

            if (!strFile.isEmpty())
            {
                QFile newFile(strFile);
                newFile.open(QIODevice::WriteOnly);
                newFile.write(m_sence->toJson());
            }
        });

        connect(loadAction, &QAction::triggered, this, [=]{
            QString strJson = QFileDialog::getOpenFileName(
                this,
                tr("选择布局文件"),
                "",
                tr("布局文件(*.json);;所有文件(*.*)")
                );

            if (!strJson.isEmpty())
            {
                ui->lineEditJsonFile->setText(strJson);
                m_sence->LoadFromJson(strJson);
            }
        });
        connect(copy0Action, &QAction::triggered, this, [=]{
            m_sence->CopyJson();
            QMessageBox::information(this,"提示","键盘布局JSON格式数据已复制!");
        });
        connect(copy1Action, &QAction::triggered, this, [=]{
            m_sence->CopyKey();
        });
        connect(pasteAction, &QAction::triggered, this, [=]{
            m_sence->PasteKey();
        });
        connect(renameAction, &QAction::triggered, this, [=]{
            QString strFile = ui->lineEditJsonFile->text().trimmed();
            if(!strFile.isEmpty())
            {
                if(!strFile.contains(':'))
                    strFile = strPath + strFile;
                QFile delFile(strFile);
                if(delFile.exists())
                {
                    QString strNewFile = QFileDialog::getSaveFileName(
                        this,
                        tr("选择布局文件"),
                        "keyboard-layout-ABCD.json",
                        tr("布局文件(*.json);;所有文件(*.*)")
                        );

                    if (!strNewFile.isEmpty())
                    {
                        if(delFile.rename(strNewFile))
                        {
                            ui->lineEditJsonFile->setText(strNewFile);
                            ui->pushButtonSave->click();
                        }
                        else
                        {
                            QMessageBox::critical(this,"提示","文件重命名失败!");
                        }
                    }
                }
            }
        });

        connect(deleteAction, &QAction::triggered, this, [=]{
            if(QMessageBox::question(this,"提示","确定要删除此Layout吗？") != QMessageBox::Yes) return;
            m_sence->DeleteJson();
            ui->lineEditJsonFile->clear();
            ui->pushButtonSave->click();
        });

        connect(ui->pushButtonMore,&QPushButton::clicked,this,[=]{
            QRect rect = pSubMenu->geometry();
            QPoint pos = ui->pushButtonMore->mapToGlobal(QPoint(0,0));
            pSubMenu->setGeometry(QRect(pos.x(),pos.y()+22,rect.width(),200));
            pSubMenu->adjustSize();
            pSubMenu->show();
        });

        connect(ui->checkBoxRound,&QCheckBox::clicked,this,[=](bool checked){
            m_sence->setVolRoundButon(checked);
        });

        ui->pushButtonSave->click();
    }

    connect(ui->pushButtonAddImg,&QPushButton::clicked,this,[=]{
        if(m_bCtrlPressed)
        {
            ui->graphicsView->addLine(200);
            return;
        }

        if(m_bShiftPressed)
        {
            ui->graphicsView->addLine(200,false);
            return;
        }

        if(m_bAltPressed)
        {
            ui->graphicsView->addText("Hello World!");
            return;
        }

        QString strImg = QFileDialog::getOpenFileName(
            this,
            tr("选择图片"),
            "",
            tr("图片文件(*.png *.jpg *.jpeg *.bmp *.tiff);;所有文件(*.*)")
            );

        if (!strImg.isEmpty())
        {
            auto items= m_sence->selectedItems();

            if(items.count() == 1)
            {
                auto itemKey = dynamic_cast<QGraphicsKeyItem*>(items[0]);
                if(itemKey)
                {
                    itemKey->setImage(QImage(strImg));
                }
                return;
            }
            ui->graphicsView->addImage(QImage(strImg));
        }
    });
    QTimer::singleShot(200,this,[=]{
       ui->frameEdit->setFixedWidth(550);
    });
    connect(ui->checkBoxOntop,&QCheckBox::toggled,this,[=](bool checked){
        QWindow *pWin = windowHandle();
        if(checked)
            pWin->setFlags(pWin->flags() | Qt::WindowStaysOnTopHint);
        else
            pWin->setFlags(pWin->flags() & ~Qt::WindowStaysOnTopHint);
        show();
    });
}

void DialogKeyboard::UpdateRow(QGraphicsItem *item)
{
    auto itemKey = dynamic_cast<QGraphicsKeyItem*>(item);
    if(itemKey)
    {
        int count = m_pModel->rowCount();
        for(int i=0; i<count; i++)
        {
            if(m_pModel->item(i)->data().toInt() == (int)item)
            {
                updating=true;
                m_pModel->item(i,0)->setText(itemKey->text());
                m_pModel->item(i,1)->setText(QString("%1").arg(itemKey->hid()));
                m_pModel->item(i,2)->setText(QString("%1").arg(itemKey->x()));
                m_pModel->item(i,3)->setText(QString("%1").arg(itemKey->y()));
                m_pModel->item(i,4)->setText(QString("%1").arg(itemKey->w()));
                m_pModel->item(i,5)->setText(QString("%1").arg(itemKey->h()));
                m_pModel->item(i,6)->setText(QString("%1").arg(itemKey->rx()));
                m_pModel->item(i,7)->setText(QString("%1").arg(itemKey->ry()));
                m_pModel->item(i,8)->setText(QString::asprintf("%03d",(int)itemKey->zValue()));
                updating=false;
                return;
            }
        }

        auto item0=new QStandardItem(itemKey->text());
        auto item1=new QStandardItem(QString("%1").arg(itemKey->hid()));
        auto item2=new QStandardItem(QString("%1").arg(itemKey->x()));
        auto item3=new QStandardItem(QString("%1").arg(itemKey->y()));
        auto item4=new QStandardItem(QString("%1").arg(itemKey->w()));
        auto item5=new QStandardItem(QString("%1").arg(itemKey->h()));
        auto item6=new QStandardItem(QString("%1").arg(itemKey->rx()));
        auto item7=new QStandardItem(QString("%1").arg(itemKey->ry()));
        auto item8=new QStandardItem(QString("%1").arg(itemKey->zValue()));
        QFont font = this->font();
        font.setFamily("微软雅黑");
        font.setPixelSize(14);
        font.setBold(true);
        item0->setFont(font);

        item0->setData((int)item);
        m_pModel->appendRow({item0,item1,item2,item3,item4,item5,item6,item7,item8});
    }
}

void DialogKeyboard::MoveGroup(int type,int step)
{
    float fStep = ui->spinBoxStep->value();
    if(step != 0) fStep = step;
    ui->graphicsView->moveGroup(type,fStep);
}

DialogKeyboard::~DialogKeyboard()
{
    delete ui;
}

void DialogKeyboard::keyPressEvent(QKeyEvent *event)
{
    if(event->key() == Qt::Key_Shift)   m_bShiftPressed = true;
    if(event->key() == Qt::Key_Control) m_bCtrlPressed  = true;
    if(event->key() == Qt::Key_Alt)     m_bAltPressed   = true;

    QDialog::keyPressEvent(event);
}
void DialogKeyboard::keyReleaseEvent(QKeyEvent *event)
{
    if(event->key() == Qt::Key_Shift)   m_bShiftPressed = false;
    if(event->key() == Qt::Key_Control) m_bCtrlPressed  = false;
    if(event->key() == Qt::Key_Alt)     m_bAltPressed   = false;

    QDialog::keyReleaseEvent(event);
}
