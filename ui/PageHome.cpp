#include "pages.h"
#include <QFrame>
#include <QIcon>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QProgressBar>
#include <QVBoxLayout>
#include <QVector>

static QString latestMonth()
{
    QString m;
    for (Reading *r = g_readings; r; r = r->next) {
        QString cur = QString::fromUtf8(r->month);
        if (cur > m) m = cur;
    }
    return m.isEmpty() ? QStringLiteral("2026-12") : m;
}

static QFrame *makeKpi(const QString &label, QLabel **valueOut, const QString &icon, const QString &accent = QString())
{
    QFrame *f = new QFrame;
    f->setObjectName(accent.isEmpty() ? "kpiCard" : "kpiCard" + accent);
    QVBoxLayout *l = new QVBoxLayout(f);
    l->setContentsMargins(14, 12, 14, 12);
    l->setSpacing(4);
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

/* E-01：逐批次核验水费+电费=账单合计，以及三规则总额守恒 */
static QString checkConservation()
{
    struct Batch { QString room, month; long long w = 0, p = 0, r = 0, t = 0; };
    QVector<Batch> batches;
    for (Bill *b = g_bills; b; b = b->next) {
        QString rm = QString::fromUtf8(b->roomNo), mo = QString::fromUtf8(b->month);
        int idx = -1;
        for (int i = 0; i < batches.size(); ++i) {
            if (batches[i].room == rm && batches[i].month == mo) { idx = i; break; }
        }
        if (idx < 0) { Batch nb; nb.room = rm; nb.month = mo; batches.append(nb); idx = batches.size() - 1; }
        batches[idx].w += b->waterCents;
        batches[idx].p += b->publicElecCents;
        batches[idx].r += b->privateElecCents;
        batches[idx].t += b->totalCents;
    }
    int bad = 0;
    for (const Batch &bt : batches) {
        if (bt.w + bt.p + bt.r != bt.t) ++bad;
        RuleCompareOut cmp[32];
        int n = compareAllocationRules(bt.room.toUtf8().constData(),
                                       bt.month.toUtf8().constData(), cmp, 32);
        if (n > 0) {
            long long sd = 0, sa = 0, sw = 0;
            for (int i = 0; i < n; ++i) {
                sd += cmp[i].byDayCents; sa += cmp[i].byAvgCents; sw += cmp[i].byWeightCents;
            }
            if (sd != bt.t || sa != bt.t || sw != bt.t) ++bad;
        }
    }
    return bad == 0
        ? QStringLiteral("对账状态：分摊守恒通过 ✓（%1 个结算批次，水费+电费=账单合计，三规则总额一致，每人误差 < 1 分）")
              .arg(batches.size())
        : QStringLiteral("对账异常：%1 个批次守恒校验未通过，请核对账单数据").arg(bad);
}

PageHome::PageHome(QWidget *parent) : C6Page(parent)
{
    QVBoxLayout *lay = new QVBoxLayout(this);
    lay->setContentsMargins(6, 6, 6, 6);
    lay->setSpacing(12);

    QLabel *title = new QLabel(QStringLiteral("系统说明与数据总览"), this);
    title->setObjectName("pageTitle");
    lay->addWidget(title);

    /* 4 张 KPI 数字卡 */
    QLabel *vWater = nullptr, *vElec = nullptr, *vPay = nullptr, *vScale = nullptr;
    QHBoxLayout *kpi = new QHBoxLayout;
    kpi->setSpacing(12);
    kpi->addWidget(makeKpi("当月水费总额", &vWater, ":/icons/kpi_water_cyan.svg"), 1);
    kpi->addWidget(makeKpi("当月电费总额", &vElec, ":/icons/kpi_elec_purple.svg", "Purple"), 1);
    kpi->addWidget(makeKpi("缴费进度", &vPay, ":/icons/kpi_paid_green.svg", "Green"), 1);
    kpi->addWidget(makeKpi("宿舍 / 抄表记录", &vScale, ":/icons/kpi_total_amber.svg", "Amber"), 1);
    m_kpiWater = vWater; m_kpiElec = vElec; m_kpiPay = vPay; m_kpiScale = vScale;
    lay->addLayout(kpi);

    QFrame *reconBar = new QFrame(this);
    reconBar->setObjectName("tipBar");
    QHBoxLayout *rl = new QHBoxLayout(reconBar);
    m_reconcile = new QLabel(reconBar);
    m_reconcile->setObjectName("statBadge");
    rl->addWidget(m_reconcile);
    lay->addWidget(reconBar);

    QFrame *card = new QFrame(this);
    card->setObjectName("card");
    QVBoxLayout *cl = new QVBoxLayout(card);
    QLabel *ct = new QLabel(QStringLiteral("当前宿舍月度结算概况"), card);
    ct->setObjectName("cardTitle");
    m_summary = new QLabel(card);
    m_summary->setWordWrap(true);
    m_payBar = new QProgressBar(card);
    m_payBar->setRange(0, 100);
    cl->addWidget(ct);
    cl->addWidget(m_summary);
    cl->addWidget(m_payBar);
    lay->addWidget(card);

    /* 分组说明卡 */
    QLabel *gt = new QLabel(QStringLiteral("业务模型与系统说明"), this);
    gt->setObjectName("cardTitle");
    lay->addWidget(gt);
    QGridLayout *grid = new QGridLayout;
    grid->setSpacing(12);
    const QString titles[4] = {
        "多宿舍与三角色权限", "三池最大余数法分摊",
        "CSV + txt 双写与迁移", "模型边界与教学级门禁"
    };
    const QString bodies[4] = {
        "Room 链表管理多宿舍；抄表主键 (roomNo, month)，账单主键 (roomNo, month, id)，学号全校唯一。管理员全权、成员仅本宿舍与本人、维护者不可缴费。",
        "水费池 Cw 与公共电费池 Cpub 按在宿天数 Di 分摊，个人电器电费池 Cpri 按 Ki = Di × Σ(功率 × 日均小时) 分摊；逐池守恒、每人误差 < 1 分。",
        "7 个 UTF-8 BOM CSV 主文件可供 Excel 直接核对，backup/ 下 7 个 txt 备份同步刷新，支持恢复与 V2.2 旧数据自动迁移（*.csv.v2）。",
        "总表计费为加权估算模型，非实测计费；32 位 FNV-1a 密码散列与角色校验为教学级单机门禁，不作为真实安全机制。"
    };
    for (int i = 0; i < 4; ++i) {
        QFrame *f = new QFrame(this);
        f->setObjectName("infoCard");
        QVBoxLayout *fl = new QVBoxLayout(f);
        QLabel *h = new QLabel(titles[i], f);
        h->setObjectName("cardTitle");
        QLabel *b = new QLabel(bodies[i], f);
        b->setWordWrap(true);
        b->setObjectName("cardSub");
        fl->addWidget(h);
        fl->addWidget(b);
        grid->addWidget(f, i / 2, i % 2);
    }
    lay->addLayout(grid);

    QFrame *tip = new QFrame(this);
    tip->setObjectName("tipBar");
    QHBoxLayout *tl = new QHBoxLayout(tip);
    m_info = new QLabel(QStringLiteral(
        "操作提示：Tab 切换输入框 · 回车确认 · 点击左侧导航直达功能 · 关键修改自动双写 CSV/txt"),
        tip);
    m_info->setObjectName("hint");
    tl->addWidget(m_info);
    lay->addWidget(tip);
    lay->addStretch();
}

void PageHome::refresh()
{
    m_reconcile->setText(checkConservation());
    StatsOut st{};
    QString month = latestMonth();
    QString room = c6ui::activeRoom();
    int rc = collectStats(room.toUtf8().constData(), month.toUtf8().constData(), &st);
    if (rc != 0) {
        m_kpiWater->setText("¥0.00");
        m_kpiElec->setText("¥0.00");
        m_kpiPay->setText("0%");
        m_kpiScale->setText("—");
        m_summary->setText(QStringLiteral("当前宿舍（%1）在 %2 暂无账单统计，请先录入抄表并生成账单。")
                           .arg(room, month));
        m_payBar->setValue(0);
        return;
    }
    double total = st.paidCents + st.unpaidCents;
    int pct = total > 0 ? (int)(st.paidCents * 100 / total) : 0;
    m_kpiWater->setText("¥" + c6ui::yuan(st.totalWaterCents));
    m_kpiElec->setText("¥" + c6ui::yuan(st.totalElecCents));
    m_kpiPay->setText(QString("%1%  (%2/%3)").arg(pct).arg(st.payerCount)
                      .arg(st.payerCount + st.unpaidCount));
    m_kpiScale->setText(QString("%1 间 / %2 条").arg(st.roomCount).arg(st.readingCount));
    m_summary->setText(
        QStringLiteral("宿舍 %1 · 月份 %2    已缴 ¥%3    未缴 ¥%4（%5 人）")
            .arg(room, month, c6ui::money(st.paidCents), c6ui::money(st.unpaidCents))
            .arg(st.unpaidCount));
    m_payBar->setValue(pct);
    m_payBar->setFormat(QStringLiteral("缴费进度 %1%").arg(pct));
}

void PageHome::resetRoom() {}
