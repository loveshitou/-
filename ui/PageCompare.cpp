#include "pages.h"
#include <QIcon>
#include <QComboBox>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QTableWidget>
#include <QVBoxLayout>

PageCompare::PageCompare(QWidget *parent) : C6Page(parent)
{
    QVBoxLayout *lay = new QVBoxLayout(this);
    QLabel *title = new QLabel(QStringLiteral("三种分摊规则对比"), this);
    title->setObjectName("pageTitle");
    lay->addWidget(title);

    QLabel *desc = new QLabel(QStringLiteral(
        "按日分摊：每日总账按当日总在寝人数均分；平均分摊：按人天数占比；加权分摊：本系统水费/公共电费按在宿天数、个人电器电费按电器权重。三套总额均精确守恒。"), this);
    desc->setObjectName("hint");
    desc->setWordWrap(true);
    lay->addWidget(desc);

    QHBoxLayout *top = new QHBoxLayout;
    m_roomSel = new QComboBox(this);
    m_month = new QLineEdit(this);
    m_month->setText("2026-12");
    QPushButton *btn = new QPushButton(QStringLiteral("刷新对比"), this);
        btn->setIcon(QIcon(":/icons/act_search_white.svg"));
        btn->setIconSize(QSize(16, 16));
    btn->setObjectName("primaryBtn");
    top->addWidget(new QLabel("宿舍")); top->addWidget(m_roomSel);
    top->addWidget(new QLabel("月份")); top->addWidget(m_month);
    top->addWidget(btn); top->addStretch();
    lay->addLayout(top);

    m_table = new QTableWidget(0, 7, this);
    m_table->setHorizontalHeaderLabels({"学号", "姓名", "在宿", "按日分摊", "平均分摊", "加权分摊", "加权-平均"});
    m_table->horizontalHeader()->setStretchLastSection(true);
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    lay->addWidget(m_table, 1);
    m_summary = new QLabel(this);
    lay->addWidget(m_summary);

    connect(btn, &QPushButton::clicked, this, &PageCompare::onRefresh);
}

void PageCompare::refresh()
{
    c6ui::fillRooms(m_roomSel, c6ui::activeRoom());
    onRefresh();
}

void PageCompare::onRefresh()
{
    if (!c6ui::validMonthInput(m_month, this)) return;
    RuleCompareOut out[32];
    int n = compareAllocationRules(c6ui::currentRoom(m_roomSel).toUtf8().constData(),
                                   m_month->text().trimmed().toUtf8().constData(), out, 32);
    if (n < 0) { c6ui::warnErr(this, n == -2 ? ERR_PERM_DENIED : -1); return; }
    m_table->setRowCount(0);
    long long sd = 0, sa = 0, sw = 0;
    for (int i = 0; i < n; ++i) {
        int r = m_table->rowCount();
        m_table->insertRow(r);
        m_table->setItem(r, 0, new QTableWidgetItem(QString::fromUtf8(out[i].id)));
        m_table->setItem(r, 1, new QTableWidgetItem(QString::fromUtf8(out[i].name)));
        m_table->setItem(r, 2, new QTableWidgetItem(QString::number(out[i].daysPresent)));
        m_table->setItem(r, 3, new QTableWidgetItem(c6ui::money(out[i].byDayCents)));
        m_table->setItem(r, 4, new QTableWidgetItem(c6ui::money(out[i].byAvgCents)));
        m_table->setItem(r, 5, new QTableWidgetItem(c6ui::money(out[i].byWeightCents)));
        m_table->setItem(r, 6, new QTableWidgetItem(c6ui::money(out[i].diffCents)));
        sd += out[i].byDayCents; sa += out[i].byAvgCents; sw += out[i].byWeightCents;
    }
    m_summary->setText(QStringLiteral("三套总额守恒核对：按日 ¥%1 / 平均 ¥%2 / 加权 ¥%3（差额反映个人电器使用强度差异）")
        .arg(c6ui::money(sd), c6ui::money(sa), c6ui::money(sw)));
}

void PageCompare::resetRoom() { c6ui::fillRooms(m_roomSel, c6ui::activeRoom(), false); }
