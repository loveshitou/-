#include "pages.h"
#include <QIcon>
#include <QComboBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QVBoxLayout>
#include <cmath>
#include "store.h"

static QString prevMonth(const QString &m)
{
    if (m.length() != 7 || m[4] != '-') return QString();
    int y = m.left(4).toInt(), mo = m.mid(5, 2).toInt();
    if (mo == 1) { --y; mo = 12; } else --mo;
    return QString("%1-%2").arg(y).arg(mo, 2, 10, QChar('0'));
}

PageReading::PageReading(QWidget *parent) : C6Page(parent)
{
    QVBoxLayout *lay = new QVBoxLayout(this);
    QLabel *title = new QLabel(QStringLiteral("月度总表抄表录入与修改"), this);
    title->setObjectName("pageTitle");
    lay->addWidget(title);

    QLabel *desc = new QLabel(QStringLiteral(
        "按宿舍与月份录入总水表、总电表上下月读数；本月读数不得小于上月读数，同月同宿舍记录唯一。"), this);
    desc->setObjectName("hint");
    lay->addWidget(desc);

    QHBoxLayout *top = new QHBoxLayout;
    m_roomSel = new QComboBox(this);
    m_month = new QLineEdit(this);
    m_month->setPlaceholderText("YYYY-MM");
    m_month->setText("2026-12");
    top->addWidget(new QLabel("宿舍")); top->addWidget(m_roomSel);
    top->addWidget(new QLabel("月份")); top->addWidget(m_month);
    top->addStretch();
    lay->addLayout(top);

    QHBoxLayout *w = new QHBoxLayout;
    m_w0 = new QLineEdit(this); m_w1 = new QLineEdit(this);
    w->addWidget(new QLabel("水表上月（吨）")); w->addWidget(m_w0);
    w->addWidget(new QLabel("水表本月（吨）")); w->addWidget(m_w1);
    lay->addLayout(w);

    QHBoxLayout *e = new QHBoxLayout;
    m_e0 = new QLineEdit(this); m_e1 = new QLineEdit(this);
    e->addWidget(new QLabel("电表上月（度）")); e->addWidget(m_e0);
    e->addWidget(new QLabel("电表本月（度）")); e->addWidget(m_e1);
    lay->addLayout(e);

    QHBoxLayout *btns = new QHBoxLayout;
    QPushButton *save = new QPushButton(QStringLiteral("保存抄表"), this);
        save->setIcon(QIcon(":/icons/act_check_green.svg"));
        save->setIconSize(QSize(16, 16));
    save->setObjectName("primaryBtn");
    QPushButton *prev = new QPushButton(QStringLiteral("读取上月读数"), this);
        prev->setIcon(QIcon(":/icons/act_download_cyan.svg"));
        prev->setIconSize(QSize(16, 16));
    btns->addWidget(save); btns->addWidget(prev); btns->addStretch();
    lay->addLayout(btns);

    QFrame *previewBar = new QFrame(this);
    previewBar->setObjectName("tipBar");
    QHBoxLayout *pl = new QHBoxLayout(previewBar);
    m_preview = new QLabel(QStringLiteral("输入读数后实时预览本月用量与预估费用"), previewBar);
    m_preview->setObjectName("hint");
    m_preview->setWordWrap(true);
    pl->addWidget(m_preview);
    lay->addWidget(previewBar);

    m_hint = new QLabel(this);
    m_hint->setObjectName("hint");
    lay->addWidget(m_hint);
    lay->addStretch();

    connect(m_roomSel, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &PageReading::refresh);
    connect(save, &QPushButton::clicked, this, &PageReading::onSave);
    connect(prev, &QPushButton::clicked, this, &PageReading::onLoadPrev);
    connect(m_w0, &QLineEdit::textChanged, this, &PageReading::onPreview);
    connect(m_w1, &QLineEdit::textChanged, this, &PageReading::onPreview);
    connect(m_e0, &QLineEdit::textChanged, this, &PageReading::onPreview);
    connect(m_e1, &QLineEdit::textChanged, this, &PageReading::onPreview);
}

void PageReading::refresh()
{
    if (!c6ui::validMonthInput(m_month, this)) return;
    c6ui::fillRooms(m_roomSel, c6ui::activeRoom());
    Reading *r = findReadingByMonth(c6ui::currentRoom(m_roomSel).toUtf8().constData(),
                                    m_month->text().trimmed().toUtf8().constData());
    if (r) {
        m_w0->setText(QString::number(r->wPrev, 'g', 10));
        m_w1->setText(QString::number(r->wCurr, 'g', 10));
        m_e0->setText(QString::number(r->ePrev, 'g', 10));
        m_e1->setText(QString::number(r->eCurr, 'g', 10));
        m_hint->setText(QStringLiteral("该月已有抄表记录，点击「保存抄表」将修改现有记录。"));
    } else {
        m_hint->setText(QStringLiteral("该月尚无抄表记录，可直接录入。"));
    }
    onPreview();
}

void PageReading::onPreview()
{
    if (!isValidMonth(m_month->text().trimmed().toUtf8().constData())) {
        m_preview->setText(QStringLiteral("月份格式非法，应为 YYYY-MM。")); return;
    }
    Room *rm = findRoom(c6ui::currentRoom(m_roomSel).toUtf8().constData());
    if (!rm) { m_preview->setText(QStringLiteral("请选择宿舍以预览用量与费用")); return; }
    double w0 = m_w0->text().trimmed().toDouble();
    double w1 = m_w1->text().trimmed().toDouble();
    double e0 = m_e0->text().trimmed().toDouble();
    double e1 = m_e1->text().trimmed().toDouble();
    if (w0 < 0 || e0 < 0 || w1 < w0 || e1 < e0) {
        m_preview->setText(QStringLiteral("读数倒挂或为负，请检查输入。"));
        return;
    }
    double w = w1 - w0, e = e1 - e0;
    long long cw = (long long)(w * rm->waterPrice * 100.0 + 0.5);
    long long ce = (long long)(e * rm->elecPrice * 100.0 + 0.5);
    m_preview->setText(QStringLiteral("实时预估：用水 %1 吨（水费 ¥%2） + 用电 %3 度（电费 ¥%4，公共占比 %5） = 合计 ¥%6")
        .arg(w, 0, 'f', 1).arg(c6ui::money(cw))
        .arg(e, 0, 'f', 1).arg(c6ui::money(ce))
        .arg(rm->publicRatio, 0, 'f', 2)
        .arg(c6ui::money(cw + ce)));
}

void PageReading::onLoadPrev()
{
    if (!c6ui::validMonthInput(m_month, this)) return;
    QByteArray room = c6ui::currentRoom(m_roomSel).toUtf8();
    QByteArray pm = prevMonth(m_month->text().trimmed()).toUtf8();
    Reading *r = findReadingByMonth(room.data(), pm.data());
    if (!r) {
        m_w0->setText("0"); m_e0->setText("0");
        m_hint->setText(QStringLiteral("未找到上月抄表，上月读数已置 0。"));
        return;
    }
    m_w0->setText(QString::number(r->wCurr, 'g', 10));
    m_e0->setText(QString::number(r->eCurr, 'g', 10));
    m_hint->setText(QStringLiteral("已读取 %1 本月读数作为上月读数。").arg(QString::fromUtf8(pm.data())));
}

void PageReading::onSave()
{
    if (!c6ui::validMonthInput(m_month, this)) return;
    QByteArray room = c6ui::currentRoom(m_roomSel).toUtf8();
    QByteArray month = m_month->text().trimmed().toUtf8();
    bool ok = false;
    double w0 = m_w0->text().trimmed().toDouble(&ok);
    if (!ok || !std::isfinite(w0)) { c6ui::warn(this, QStringLiteral("水表上月读数非法。")); return; }
    double w1 = m_w1->text().trimmed().toDouble(&ok);
    if (!ok || !std::isfinite(w1)) { c6ui::warn(this, QStringLiteral("水表本月读数非法。")); return; }
    double e0 = m_e0->text().trimmed().toDouble(&ok);
    if (!ok || !std::isfinite(e0)) { c6ui::warn(this, QStringLiteral("电表上月读数非法。")); return; }
    double e1 = m_e1->text().trimmed().toDouble(&ok);
    if (!ok || !std::isfinite(e1)) { c6ui::warn(this, QStringLiteral("电表本月读数非法。")); return; }
    int rc;
    if (findReadingByMonth(room.data(), month.data())) {
        rc = updateReading(room.data(), month.data(), w0, w1, e0, e1);
    } else {
        rc = addReading(room.data(), month.data(), w0, w1, e0, e1);
    }
    if (rc != 0) { c6ui::warnErr(this, rc); return; }
    c6ui::info(this, QStringLiteral("抄表已保存并双写落盘。"));
    refresh();
}

void PageReading::resetRoom() { c6ui::fillRooms(m_roomSel, c6ui::activeRoom(), false); }
