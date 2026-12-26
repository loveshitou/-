#include "pages.h"
#include <QComboBox>
#include <QFrame>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QProgressBar>
#include <QPushButton>
#include <QTableWidget>
#include <QVBoxLayout>

static QFrame *billKpi(const QString &label, QLabel **valueOut, const QString &accent = QString())
{
    QFrame *f = new QFrame;
    f->setObjectName(accent.isEmpty() ? "kpiCard" : "kpiCard" + accent);
    QVBoxLayout *l = new QVBoxLayout(f);
    l->setContentsMargins(12, 10, 12, 10);
    l->setSpacing(2);
    QLabel *v = new QLabel("¥0.00", f);
    v->setObjectName(accent.isEmpty() ? "kpiValue" : "kpiValue" + accent);
    QLabel *cap = new QLabel(label, f);
    cap->setObjectName("kpiLabel");
    l->addWidget(v);
    l->addWidget(cap);
    *valueOut = v;
    return f;
}

PageBills::PageBills(QWidget *parent) : C6Page(parent)
{
    QVBoxLayout *lay = new QVBoxLayout(this);
    QLabel *title = new QLabel(QStringLiteral("账单生成、查询与缴费确认"), this);
    title->setObjectName("pageTitle");
    lay->addWidget(title);

    QHBoxLayout *kpi = new QHBoxLayout;
    kpi->setSpacing(10);
    kpi->addWidget(billKpi("水费合计", &m_kpiWater), 1);
    kpi->addWidget(billKpi("电费合计", &m_kpiElec, "Purple"), 1);
    kpi->addWidget(billKpi("账单总计", &m_kpiTotal, "Amber"), 1);
    kpi->addWidget(billKpi("缴费进度", &m_kpiPaid, "Green"), 1);
    lay->addLayout(kpi);

    QHBoxLayout *top = new QHBoxLayout;
    m_roomSel = new QComboBox(this);
    m_month = new QLineEdit(this);
    m_month->setPlaceholderText("YYYY-MM");
    m_month->setText("2026-12");
    QPushButton *gen = new QPushButton(QStringLiteral("生成账单"), this);
    gen->setObjectName("primaryBtn");
    QPushButton *query = new QPushButton(QStringLiteral("查询账单"), this);
    QPushButton *exp = new QPushButton(QStringLiteral("导出报表"), this);
    QPushButton *cmp = new QPushButton(QStringLiteral("算法对比"), this);
    connect(cmp, &QPushButton::clicked, this, &PageBills::compareRequested);
    top->addWidget(new QLabel("宿舍")); top->addWidget(m_roomSel);
    top->addWidget(new QLabel("月份")); top->addWidget(m_month);
    top->addWidget(gen); top->addWidget(query); top->addWidget(exp); top->addWidget(cmp);
    top->addStretch();
    lay->addLayout(top);

    m_table = new QTableWidget(0, 12, this);
    m_table->setHorizontalHeaderLabels({"宿舍", "月份", "学号", "姓名", "在宿",
                                        "水费", "公共电费", "个人电器", "合计", "状态", "缴费时间", "操作"});
    m_table->horizontalHeader()->setStretchLastSection(true);
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    lay->addWidget(m_table, 1);

    m_summary = new QLabel(this);
    m_summary->setWordWrap(true);
    m_payBar = new QProgressBar(this);
    m_payBar->setRange(0, 100);
    lay->addWidget(m_summary);
    lay->addWidget(m_payBar);

    connect(gen, &QPushButton::clicked, this, &PageBills::onGenerate);
    connect(query, &QPushButton::clicked, this, &PageBills::onQuery);
    connect(exp, &QPushButton::clicked, this, &PageBills::onExport);
}

void PageBills::refresh()
{
    c6ui::fillRooms(m_roomSel, c6ui::activeRoom());
    onQuery();
}

void PageBills::onGenerate()
{
    int rc = generateBills(c6ui::currentRoom(m_roomSel).toUtf8().constData(),
                           m_month->text().trimmed().toUtf8().constData());
    if (rc != 0) { c6ui::warnErr(this, rc); return; }
    c6ui::info(this, QStringLiteral("账单已生成并双写落盘。"));
    onQuery();
}

void PageBills::onQuery()
{
    BillOut out[64];
    int n = queryBillsByMonth(c6ui::currentRoom(m_roomSel).toUtf8().constData(),
                              m_month->text().trimmed().toUtf8().constData(), out, 64);
    if (n < 0) { c6ui::warnErr(this, n); return; }
    m_table->setRowCount(0);
    long long total = 0, paid = 0, water = 0, elec = 0;
    int paidCnt = 0;
    bool canPay = g_currentUser && g_currentUser->role != ROLE_MAINTAINER;
    for (int i = 0; i < n; ++i) {
        int r = m_table->rowCount();
        m_table->insertRow(r);
        m_table->setItem(r, 0, new QTableWidgetItem(QString::fromUtf8(out[i].roomNo)));
        m_table->setItem(r, 1, new QTableWidgetItem(QString::fromUtf8(out[i].month)));
        m_table->setItem(r, 2, new QTableWidgetItem(QString::fromUtf8(out[i].id)));
        m_table->setItem(r, 3, new QTableWidgetItem(QString::fromUtf8(out[i].name)));
        m_table->setItem(r, 4, new QTableWidgetItem(QString::number(out[i].daysPresent)));
        m_table->setItem(r, 5, new QTableWidgetItem(c6ui::money(out[i].waterCents)));
        m_table->setItem(r, 6, new QTableWidgetItem(c6ui::money(out[i].publicElecCents)));
        m_table->setItem(r, 7, new QTableWidgetItem(c6ui::money(out[i].privateElecCents)));
        m_table->setItem(r, 8, new QTableWidgetItem(c6ui::money(out[i].totalCents)));
        m_table->setItem(r, 9, new QTableWidgetItem(out[i].paid ? "已缴" : "未缴"));
        m_table->setItem(r, 10, new QTableWidgetItem(QString::fromUtf8(out[i].paidTime)));
        if (!out[i].paid && canPay) {
            QPushButton *btn = new QPushButton(QStringLiteral("确认缴费"), m_table);
            btn->setObjectName("successBtn");
            btn->setProperty("room", QString::fromUtf8(out[i].roomNo));
            btn->setProperty("month", QString::fromUtf8(out[i].month));
            btn->setProperty("id", QString::fromUtf8(out[i].id));
            connect(btn, &QPushButton::clicked, this, &PageBills::onPay);
            m_table->setCellWidget(r, 11, btn);
        }
        water += out[i].waterCents;
        elec += out[i].publicElecCents + out[i].privateElecCents;
        total += out[i].totalCents;
        if (out[i].paid) { paid += out[i].totalCents; ++paidCnt; }
    }
    int pct = total > 0 ? (int)(paid * 100 / total) : 0;
    m_kpiWater->setText("¥" + c6ui::money(water));
    m_kpiElec->setText("¥" + c6ui::money(elec));
    m_kpiTotal->setText("¥" + c6ui::money(total));
    m_kpiPaid->setText(QString("%1%  (%2/%3)").arg(pct).arg(paidCnt).arg(n));
    m_summary->setText(QStringLiteral("%1 人 · 已缴 %2 人 ¥%3 · 未缴 %4 人 ¥%5")
        .arg(n).arg(paidCnt).arg(c6ui::money(paid))
        .arg(n - paidCnt).arg(c6ui::money(total - paid)));
    m_payBar->setValue(pct);
    m_payBar->setFormat(QStringLiteral("缴费进度 %1%").arg(pct));
}

void PageBills::onPay()
{
    QByteArray room = sender()->property("room").toString().toUtf8();
    QByteArray month = sender()->property("month").toString().toUtf8();
    QByteArray id = sender()->property("id").toString().toUtf8();
    int rc = markBillPaid(room.data(), month.data(), id.data(), g_currentUser);
    if (rc == -2) { c6ui::info(this, QStringLiteral("该账单已缴费，无需重复确认。")); return; }
    if (rc != 0) { c6ui::warnErr(this, rc); return; }
    c6ui::info(this, QStringLiteral("缴费已确认。"));
    onQuery();
}

void PageBills::onExport()
{
    QString path = QStringLiteral("report_%1_%2.txt")
        .arg(c6ui::currentRoom(m_roomSel), m_month->text().trimmed());
    int rc = exportMonthReport(c6ui::currentRoom(m_roomSel).toUtf8().constData(),
                               m_month->text().trimmed().toUtf8().constData(),
                               path.toUtf8().constData());
    if (rc != 0) { c6ui::warnErr(this, rc); return; }
    c6ui::info(this, QStringLiteral("报表已导出：%1").arg(path));
}

void PageBills::resetRoom() { c6ui::fillRooms(m_roomSel, c6ui::activeRoom(), false); }
