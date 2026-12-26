#include "pages.h"
#include <QIcon>
#include <QComboBox>
#include <QFormLayout>
#include <QFrame>
#include <QGridLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QTableWidget>
#include <QHeaderView>

PageRooms::PageRooms(QWidget *parent) : C6Page(parent)
{
    QVBoxLayout *lay = new QVBoxLayout(this);
    QLabel *title = new QLabel(QStringLiteral("宿舍管理与计费参数"), this);
    title->setObjectName("pageTitle");
    lay->addWidget(title);

    QGroupBox *grpRooms = new QGroupBox(QStringLiteral("宿舍列表与维护"), this);
    QVBoxLayout *gl = new QVBoxLayout(grpRooms);
    m_table = new QTableWidget(0, 5, grpRooms);
    m_table->setHorizontalHeaderLabels({"宿舍号", "楼栋", "床位", "水单价", "电单价"});
    m_table->horizontalHeader()->setStretchLastSection(true);
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    gl->addWidget(m_table);

    QGridLayout *fl = new QGridLayout;
    m_no = new QLineEdit(grpRooms); m_no->setPlaceholderText("如 A101");
    m_building = new QLineEdit(grpRooms); m_building->setPlaceholderText("如 1号楼");
    m_capacity = new QLineEdit(grpRooms); m_capacity->setPlaceholderText("1~8");
    m_wp = new QLineEdit(grpRooms); m_wp->setText("5");
    m_ep = new QLineEdit(grpRooms); m_ep->setText("0.6");
    m_ratio = new QLineEdit(grpRooms); m_ratio->setText("0.5");
    fl->addWidget(new QLabel("宿舍号"), 0, 0); fl->addWidget(m_no, 0, 1);
    fl->addWidget(new QLabel("楼栋"), 0, 2); fl->addWidget(m_building, 0, 3);
    fl->addWidget(new QLabel("床位"), 0, 4); fl->addWidget(m_capacity, 0, 5);
    fl->addWidget(new QLabel("水单价"), 1, 0); fl->addWidget(m_wp, 1, 1);
    fl->addWidget(new QLabel("电单价"), 1, 2); fl->addWidget(m_ep, 1, 3);
    fl->addWidget(new QLabel("公共占比"), 1, 4); fl->addWidget(m_ratio, 1, 5);
    gl->addLayout(fl);

    QHBoxLayout *bl = new QHBoxLayout;
    QPushButton *add = new QPushButton(QStringLiteral("新增宿舍"), grpRooms);
        add->setIcon(QIcon(":/icons/act_add_cyan.svg"));
        add->setIconSize(QSize(16, 16));
    add->setObjectName("primaryBtn");
    QPushButton *upd = new QPushButton(QStringLiteral("修改宿舍"), grpRooms);
        upd->setIcon(QIcon(":/icons/act_switch_cyan.svg"));
        upd->setIconSize(QSize(16, 16));
    QPushButton *del = new QPushButton(QStringLiteral("删除宿舍"), grpRooms);
        del->setIcon(QIcon(":/icons/act_trash_pink.svg"));
        del->setIconSize(QSize(16, 16));
    del->setObjectName("dangerBtn");
    bl->addWidget(add); bl->addWidget(upd); bl->addWidget(del); bl->addStretch();
    gl->addLayout(bl);
    lay->addWidget(grpRooms);

    QGroupBox *grpCfg = new QGroupBox(QStringLiteral("指定宿舍计费参数"), this);
    QHBoxLayout *cl = new QHBoxLayout(grpCfg);
    m_cfgRoom = new QComboBox(grpCfg);
    m_cfgWp = new QLineEdit(grpCfg);
    m_cfgEp = new QLineEdit(grpCfg);
    m_cfgRatio = new QLineEdit(grpCfg);
    cl->addWidget(new QLabel("宿舍")); cl->addWidget(m_cfgRoom);
    cl->addWidget(new QLabel("水单价")); cl->addWidget(m_cfgWp);
    cl->addWidget(new QLabel("电单价")); cl->addWidget(m_cfgEp);
    cl->addWidget(new QLabel("公共占比 α")); cl->addWidget(m_cfgRatio);
    QPushButton *saveCfg = new QPushButton(QStringLiteral("保存参数"), grpCfg);
        saveCfg->setIcon(QIcon(":/icons/act_check_green.svg"));
        saveCfg->setIconSize(QSize(16, 16));
    saveCfg->setObjectName("primaryBtn");
    cl->addWidget(saveCfg);
    lay->addWidget(grpCfg);
    lay->addStretch();

    connect(add, &QPushButton::clicked, this, &PageRooms::onAddRoom);
    connect(upd, &QPushButton::clicked, this, &PageRooms::onUpdateRoom);
    connect(del, &QPushButton::clicked, this, &PageRooms::onDeleteRoom);
    connect(saveCfg, &QPushButton::clicked, this, &PageRooms::onSaveConfig);
    connect(m_cfgRoom, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &PageRooms::onSelectRoom);
}

void PageRooms::refresh()
{
    c6ui::fillRooms(m_cfgRoom, c6ui::activeRoom());
    Room *rooms[C6_MAX_ROOM];
    int n = listRooms(rooms, C6_MAX_ROOM);
    m_table->setRowCount(0);
    for (int i = 0; i < n && i < C6_MAX_ROOM; ++i) {
        int r = m_table->rowCount();
        m_table->insertRow(r);
        m_table->setItem(r, 0, new QTableWidgetItem(QString::fromUtf8(rooms[i]->roomNo)));
        m_table->setItem(r, 1, new QTableWidgetItem(QString::fromUtf8(rooms[i]->building)));
        m_table->setItem(r, 2, new QTableWidgetItem(QString::number(rooms[i]->capacity)));
        m_table->setItem(r, 3, new QTableWidgetItem(QString::number(rooms[i]->waterPrice, 'f', 2)));
        m_table->setItem(r, 4, new QTableWidgetItem(QString::number(rooms[i]->elecPrice, 'f', 2)));
    }
    onSelectRoom();
}

void PageRooms::onSelectRoom()
{
    Room *rm = findRoom(c6ui::currentRoom(m_cfgRoom).toUtf8().constData());
    if (!rm) return;
    m_cfgWp->setText(QString::number(rm->waterPrice, 'g', 10));
    m_cfgEp->setText(QString::number(rm->elecPrice, 'g', 10));
    m_cfgRatio->setText(QString::number(rm->publicRatio, 'g', 10));
}

void PageRooms::onAddRoom()
{
    int rc = addRoom(m_no->text().trimmed().toUtf8().constData(),
                     m_building->text().trimmed().toUtf8().constData(),
                     m_capacity->text().trimmed().toInt(),
                     m_wp->text().trimmed().toDouble(),
                     m_ep->text().trimmed().toDouble(),
                     m_ratio->text().trimmed().toDouble());
    if (rc != 0) { c6ui::warnErr(this, rc); return; }
    c6ui::info(this, QStringLiteral("宿舍新增成功。"));
    m_no->clear();
    refresh();
}

void PageRooms::onUpdateRoom()
{
    int rc = updateRoom(m_no->text().trimmed().toUtf8().constData(),
                        m_building->text().trimmed().toUtf8().constData(),
                        m_capacity->text().trimmed().toInt(),
                        m_wp->text().trimmed().toDouble(),
                        m_ep->text().trimmed().toDouble(),
                        m_ratio->text().trimmed().toDouble());
    if (rc != 0) { c6ui::warnErr(this, rc); return; }
    c6ui::info(this, QStringLiteral("宿舍信息已更新。"));
    refresh();
}

void PageRooms::onDeleteRoom()
{
    if (m_no->text().trimmed().isEmpty()) { c6ui::warn(this, QStringLiteral("请输入要删除的宿舍号")); return; }
    int rc = deleteRoom(m_no->text().trimmed().toUtf8().constData());
    if (rc != 0) { c6ui::warnErr(this, rc); return; }
    c6ui::info(this, QStringLiteral("宿舍已删除。"));
    refresh();
}

void PageRooms::onSaveConfig()
{
    int rc = setRoomConfig(c6ui::currentRoom(m_cfgRoom).toUtf8().constData(),
                           m_cfgWp->text().trimmed().toDouble(),
                           m_cfgEp->text().trimmed().toDouble(),
                           m_cfgRatio->text().trimmed().toDouble());
    if (rc != 0) { c6ui::warnErr(this, rc); return; }
    c6ui::info(this, QStringLiteral("计费参数已保存并双写落盘。"));
    refresh();
}

void PageRooms::focusConfig() { m_cfgRoom->setFocus(); }
void PageRooms::focusRooms() { m_no->setFocus(); }

void PageRooms::resetRoom() { c6ui::fillRooms(m_cfgRoom, c6ui::activeRoom(), false); onSelectRoom(); }
