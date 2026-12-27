#include "pages.h"
#include <QComboBox>
#include <QDateTime>
#include <QFile>
#include <QFrame>
#include <QIcon>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QPrintPreviewDialog>
#include <QProgressBar>
#include <QPrinter>
#include <QPushButton>
#include <QTableWidget>
#include <QTextDocument>
#include <QVBoxLayout>
#include <QWidget>

static QFrame *billKpi(const QString &label, QLabel **valueOut, const QString &icon, const QString &accent = QString())
{
    QFrame *f = new QFrame;
    f->setObjectName(accent.isEmpty() ? "kpiCard" : "kpiCard" + accent);
    QVBoxLayout *l = new QVBoxLayout(f);
    l->setContentsMargins(12, 10, 12, 10);
    l->setSpacing(2);
    QHBoxLayout *top = new QHBoxLayout;
    QLabel *ic = new QLabel(f);
    ic->setPixmap(QIcon(icon).pixmap(18, 18));
    QLabel *v = new QLabel("¥0.00", f);
    v->setObjectName(accent.isEmpty() ? "kpiValue" : "kpiValue" + accent);
    top->addWidget(ic); top->addSpacing(6); top->addWidget(v); top->addStretch();
    QLabel *cap = new QLabel(label, f);
    cap->setObjectName("kpiLabel");
    l->addLayout(top);
    l->addWidget(cap);
    *valueOut = v;
    return f;
}

/* 统一收集账单：all=false 按宿舍+月份；all=true 跨宿舍全部；status 0全部/1已缴/2未缴 */
static int collectBills(const QString &room, const QString &month, bool all,
                        int status, BillOut *out, int maxCount)
{
    if (!all) {
        int n = queryBillsByMonth(room.toUtf8().constData(), month.toUtf8().constData(), out, maxCount);
        if (n < 0) return n;
        int cnt = 0;
        for (int i = 0; i < n; ++i) {
            if (status == 1 && !out[i].paid) continue;
            if (status == 2 && out[i].paid) continue;
            out[cnt++] = out[i];
        }
        return cnt;
    }
    int cnt = 0;
    QByteArray monthKey = month.toUtf8();
    for (Bill *b = g_bills; b; b = b->next) {
        if (c6ui::isMember() && QString::fromUtf8(b->roomNo) !=
            QString::fromUtf8(g_currentUser->roomNo)) continue;
        if (strcmp(b->month, monthKey.constData()) != 0) continue;
        if (status == 1 && !b->paid) continue;
        if (status == 2 && b->paid) continue;
        if (cnt >= maxCount) break;
        BillOut &o = out[cnt++];
        snprintf(o.roomNo, sizeof(o.roomNo), "%s", b->roomNo);
        snprintf(o.month, sizeof(o.month), "%s", b->month);
        snprintf(o.id, sizeof(o.id), "%s", b->id);
        snprintf(o.name, sizeof(o.name), "%s", b->name);
        o.daysPresent = b->daysPresent;
        o.waterCents = b->waterCents;
        o.publicElecCents = b->publicElecCents;
        o.privateElecCents = b->privateElecCents;
        o.totalCents = b->totalCents;
        o.paid = b->paid;
        snprintf(o.paidTime, sizeof(o.paidTime), "%s", b->paidTime);
    }
    return cnt;
}

PageBills::PageBills(QWidget *parent) : C6Page(parent)
{
    QVBoxLayout *lay = new QVBoxLayout(this);
    QLabel *title = new QLabel(QStringLiteral("账单生成、查询与缴费确认"), this);
    title->setObjectName("pageTitle");
    lay->addWidget(title);

    QHBoxLayout *kpi = new QHBoxLayout;
    kpi->setSpacing(10);
    kpi->addWidget(billKpi("水费合计", &m_kpiWater, ":/icons/kpi_water_cyan.svg"), 1);
    kpi->addWidget(billKpi("电费合计", &m_kpiElec, ":/icons/kpi_elec_purple.svg", "Purple"), 1);
    kpi->addWidget(billKpi("账单总计", &m_kpiTotal, ":/icons/kpi_total_amber.svg", "Amber"), 1);
    kpi->addWidget(billKpi("缴费进度", &m_kpiPaid, ":/icons/kpi_paid_green.svg", "Green"), 1);
    lay->addLayout(kpi);

    QHBoxLayout *top = new QHBoxLayout;
    m_roomSel = new QComboBox(this);
    m_month = new QLineEdit(this);
    m_month->setPlaceholderText("YYYY-MM");
    m_month->setText("2026-12");
    m_viewMode = new QComboBox(this);
    m_viewMode->addItem(QStringLiteral("本宿舍账单"), 0);
    m_viewMode->addItem(QStringLiteral("全部账单"), 1);
    m_statusFilter = new QComboBox(this);
    m_statusFilter->addItem(QStringLiteral("全部状态"), 0);
    m_statusFilter->addItem(QStringLiteral("仅看已缴"), 1);
    m_statusFilter->addItem(QStringLiteral("仅看未缴"), 2);
    QPushButton *gen = new QPushButton(QStringLiteral("生成账单"), this);
        gen->setIcon(QIcon(":/icons/act_add_cyan.svg"));
        gen->setIconSize(QSize(16, 16));
    gen->setObjectName("primaryBtn");
    QPushButton *query = new QPushButton(QStringLiteral("查询账单"), this);
        query->setIcon(QIcon(":/icons/act_search_white.svg"));
        query->setIconSize(QSize(16, 16));
    QPushButton *exp = new QPushButton(QStringLiteral("导出报表"), this);
        exp->setIcon(QIcon(":/icons/act_download_cyan.svg"));
        exp->setIconSize(QSize(16, 16));
    QPushButton *csv = new QPushButton(QStringLiteral("导出CSV"), this);
        csv->setIcon(QIcon(":/icons/act_csv_cyan.svg"));
        csv->setIconSize(QSize(16, 16));
    QPushButton *prn = new QPushButton(QStringLiteral("打印通知单"), this);
        prn->setIcon(QIcon(":/icons/act_print_cyan.svg"));
        prn->setIconSize(QSize(16, 16));
    QPushButton *cmp = new QPushButton(QStringLiteral("算法对比"), this);
        cmp->setIcon(QIcon(":/icons/nav_compare_cyan.svg"));
        cmp->setIconSize(QSize(16, 16));
    connect(cmp, &QPushButton::clicked, this, &PageBills::compareRequested);
    top->addWidget(new QLabel("宿舍")); top->addWidget(m_roomSel);
    top->addWidget(new QLabel("月份")); top->addWidget(m_month);
    top->addWidget(m_viewMode); top->addWidget(m_statusFilter);
    top->addWidget(gen); top->addWidget(query); top->addWidget(exp);
    top->addWidget(csv); top->addWidget(prn); top->addWidget(cmp);
    top->addStretch();
    lay->addLayout(top);

    m_table = new QTableWidget(0, 12, this);
    m_table->setHorizontalHeaderLabels({"宿舍", "月份", "学号", "姓名", "在宿",
                                        "水费", "公共电费", "个人电器", "合计", "状态", "缴费时间", "操作"});
    m_table->horizontalHeader()->setStretchLastSection(false);
    const int colWidths[12] = {72, 84, 72, 82, 54, 78, 86, 86, 84, 64, 140, 118};
    for (int c = 0; c < 12; ++c) m_table->setColumnWidth(c, colWidths[c]);
    m_table->horizontalHeader()->setSectionResizeMode(10, QHeaderView::Stretch);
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
    connect(csv, &QPushButton::clicked, this, &PageBills::onExportCsv);
    connect(prn, &QPushButton::clicked, this, &PageBills::onPrintNotice);
    connect(m_viewMode, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &PageBills::onQuery);
    connect(m_statusFilter, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &PageBills::onQuery);
}

void PageBills::refresh()
{
    c6ui::fillRooms(m_roomSel, c6ui::activeRoom());
    onQuery();
}

void PageBills::onGenerate()
{
    if (!c6ui::validMonthInput(m_month, this)) return;
    int rc = generateBills(c6ui::currentRoom(m_roomSel).toUtf8().constData(),
                           m_month->text().trimmed().toUtf8().constData());
    if (rc != 0) { c6ui::warnErr(this, rc); return; }
    c6ui::info(this, QStringLiteral("账单已生成并双写落盘。"));
    onQuery();
    emit globalDataChanged();
}

void PageBills::onQuery()
{
    if (!c6ui::validMonthInput(m_month, this)) return;
    BillOut out[512];
    int n = collectBills(c6ui::currentRoom(m_roomSel), m_month->text().trimmed(),
                         m_viewMode->currentData().toInt() == 1,
                         m_statusFilter->currentData().toInt(), out, 512);
    if (n < 0) { c6ui::warnErr(this, n); return; }
    m_table->setRowCount(0);
    long long total = 0, paid = 0, water = 0, elec = 0;
    int paidCnt = 0;
    bool canPayAll = hasPermission(g_currentUser, PERM_BILL_PAY) == 1;
    bool canPaySelf = hasPermission(g_currentUser, PERM_SELF_PAY) == 1;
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
        bool rowCanPay = !out[i].paid &&
            (canPayAll || (canPaySelf && checkMemberScope(out[i].roomNo, out[i].id)));
        if (rowCanPay) {
            QWidget *cell = new QWidget(m_table);
            QHBoxLayout *cl = new QHBoxLayout(cell);
            cl->setContentsMargins(4, 2, 4, 2);
            QPushButton *btn = new QPushButton(QStringLiteral("确认缴费"), cell);
            btn->setIcon(QIcon(":/icons/act_check_green.svg"));
            btn->setIconSize(QSize(15, 15));
            btn->setObjectName("successBtn");
            btn->setMinimumWidth(96);
            btn->setCursor(Qt::PointingHandCursor);
            btn->setToolTip(QStringLiteral("确认 %1 %2 的缴费").arg(
                QString::fromUtf8(out[i].roomNo), QString::fromUtf8(out[i].id)));
            btn->setProperty("room", QString::fromUtf8(out[i].roomNo));
            btn->setProperty("month", QString::fromUtf8(out[i].month));
            btn->setProperty("id", QString::fromUtf8(out[i].id));
            connect(btn, &QPushButton::clicked, this, &PageBills::onPay);
            cl->addWidget(btn, 0, Qt::AlignCenter);
            m_table->setCellWidget(r, 11, cell);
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
    m_summary->setText(QStringLiteral("筛选结果 %1 条 · 已缴 %2 条 ¥%3 · 未缴 %4 条 ¥%5")
        .arg(n).arg(paidCnt).arg(c6ui::money(paid))
        .arg(n - paidCnt).arg(c6ui::money(total - paid)));
    m_payBar->setValue(pct);
    m_payBar->setFormat(QStringLiteral("缴费进度 %1%").arg(pct));
}

void PageBills::onPay()
{
    QObject *btn = sender();
    if (btn == NULL) return;
    QByteArray room = btn->property("room").toString().toUtf8();
    QByteArray month = btn->property("month").toString().toUtf8();
    QByteArray id = btn->property("id").toString().toUtf8();
    int rc = markBillPaid(room.data(), month.data(), id.data(), g_currentUser);
    if (rc == -2) { c6ui::info(this, QStringLiteral("该账单已缴费，无需重复确认。")); onQuery(); return; }
    if (rc != 0) { c6ui::warnErr(this, rc); onQuery(); return; }
    c6ui::info(this, QStringLiteral("%1 %2 的缴费已确认。").arg(QString::fromUtf8(room), QString::fromUtf8(id)));
    onQuery();
    emit globalDataChanged();
}

void PageBills::onExport()
{
    if (!c6ui::validMonthInput(m_month, this)) return;
    QString path = QStringLiteral("report_%1_%2.txt")
        .arg(c6ui::currentRoom(m_roomSel), m_month->text().trimmed());
    int rc = exportMonthReport(c6ui::currentRoom(m_roomSel).toUtf8().constData(),
                               m_month->text().trimmed().toUtf8().constData(),
                               path.toUtf8().constData());
    if (rc != 0) { c6ui::warnErr(this, rc); return; }
    c6ui::info(this, QStringLiteral("报表已导出：%1").arg(path));
}

void PageBills::onExportCsv()
{
    if (!c6ui::validMonthInput(m_month, this)) return;
    BillOut out[512];
    int n = collectBills(c6ui::currentRoom(m_roomSel), m_month->text().trimmed(),
                         m_viewMode->currentData().toInt() == 1,
                         m_statusFilter->currentData().toInt(), out, 512);
    if (n < 0) { c6ui::warnErr(this, n); return; }
    QString path = QStringLiteral("bills_export_%1.csv")
        .arg(QDateTime::currentDateTime().toString("yyyyMMdd_HHmm"));
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) {
        c6ui::warn(this, QStringLiteral("无法写入 %1").arg(path)); return;
    }
    QByteArray bom("\xEF\xBB\xBF");
    f.write(bom);
    f.write("宿舍号,月份,学号,姓名,在宿天数,水费分,公共电费分,个人电器电费分,合计分,缴费状态,缴费时间\n");
    for (int i = 0; i < n; ++i) {
        QString line = QString("%1,%2,%3,%4,%5,%6,%7,%8,%9,%10,%11\n")
            .arg(QString::fromUtf8(out[i].roomNo), QString::fromUtf8(out[i].month),
                 QString::fromUtf8(out[i].id), QString::fromUtf8(out[i].name))
            .arg(out[i].daysPresent).arg(out[i].waterCents).arg(out[i].publicElecCents)
            .arg(out[i].privateElecCents).arg(out[i].totalCents)
            .arg(out[i].paid).arg(QString::fromUtf8(out[i].paidTime));
        f.write(line.toUtf8());
    }
    f.close();
    c6ui::info(this, QStringLiteral("已导出 %1 条账单到 %2（UTF-8 BOM，Excel 可直接打开）。").arg(n).arg(path));
}

void PageBills::onPrintNotice()
{
    if (!c6ui::validMonthInput(m_month, this)) return;
    BillOut out[512];
    int n = collectBills(c6ui::currentRoom(m_roomSel), m_month->text().trimmed(),
                         m_viewMode->currentData().toInt() == 1,
                         m_statusFilter->currentData().toInt(), out, 512);
    if (n <= 0) { c6ui::warn(this, QStringLiteral("当前筛选无账单可打印。")); return; }
    QString html = QStringLiteral(
        "<h2 style='color:#007A9A'>C6 宿舍水电费缴费通知单</h2>"
        "<p>筛选范围：%1　月份：%2　共 %3 条</p>"
        "<table border='1' cellspacing='0' cellpadding='5' style='border-collapse:collapse'>"
        "<tr style='background:#E0F3F8'><th>宿舍</th><th>学号</th><th>姓名</th><th>水费(元)</th>"
        "<th>公共电费(元)</th><th>个人电器(元)</th><th>合计(元)</th><th>缴费状态</th></tr>")
        .arg(m_viewMode->currentText(), m_month->text().trimmed()).arg(n);
    long long sum = 0;
    for (int i = 0; i < n; ++i) {
        html += QStringLiteral("<tr><td>%1</td><td>%2</td><td>%3</td><td>%4</td><td>%5</td>"
                               "<td>%6</td><td>%7</td><td>%8</td></tr>")
            .arg(QString::fromUtf8(out[i].roomNo), QString::fromUtf8(out[i].id),
                 QString::fromUtf8(out[i].name), c6ui::money(out[i].waterCents),
                 c6ui::money(out[i].publicElecCents), c6ui::money(out[i].privateElecCents),
                 c6ui::money(out[i].totalCents), out[i].paid ? QStringLiteral("已缴") : QStringLiteral("未缴"));
        sum += out[i].totalCents;
    }
    html += QStringLiteral("</table><p style='margin-top:12px'><b>总账核对：合计 ¥%1（水费+电费，逐池最大余数法守恒，每人误差 &lt; 1 分）</b></p>")
        .arg(c6ui::money(sum));
    QTextDocument doc;
    doc.setHtml(html);
    QPrinter printer(QPrinter::HighResolution);
    QPrintPreviewDialog preview(&printer, this);
    connect(&preview, &QPrintPreviewDialog::paintRequested, this,
            [&doc](QPrinter *printer) { doc.print(printer); });
    preview.exec();
}

void PageBills::resetRoom() { c6ui::fillRooms(m_roomSel, c6ui::activeRoom(), false); }
