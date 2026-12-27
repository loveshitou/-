#ifndef C6_UI_PAGES_H
#define C6_UI_PAGES_H

#include <QWidget>
#include <QString>
#include "common_ui.h"

class QComboBox;
class QLineEdit;
class QPushButton;
class QTableWidget;
class QLabel;
class QProgressBar;
class QToolButton;
class QTabWidget;
class QSpinBox;
class QListWidget;
class QStackedWidget;
class QScrollArea;
class QGridLayout;

class QChartView;

/* 公共页面基类：切换页面时统一刷新 */
class C6Page : public QWidget
{
    Q_OBJECT
public:
    explicit C6Page(QWidget *parent = nullptr) : QWidget(parent) {}
    virtual void refresh() {}
    virtual void resetRoom() {}   /* 当前宿舍切换后重置本页宿舍下拉 */
signals:
    void globalDataChanged();     /* 切换宿舍/恢复备份后通知 MainWindow 统一刷新 */
};

class PageHome : public C6Page
{
    Q_OBJECT
public:
    explicit PageHome(QWidget *parent = nullptr);
    void refresh() override;
    void resetRoom() override;
private:
    QLabel *m_summary;
    QLabel *m_info;
    QLabel *m_kpiWater, *m_kpiElec, *m_kpiPay, *m_kpiScale;
    QLabel *m_reconcile;          /* E-01 分摊守恒对账徽章 */
    QProgressBar *m_payBar;
};

class PageRooms : public C6Page
{
    Q_OBJECT
public:
    explicit PageRooms(QWidget *parent = nullptr);
    void refresh() override;
    void resetRoom() override;
    void focusConfig();       /* 导航“设置计费参数”时定位到参数区 */
    void focusRooms();        /* 导航“宿舍管理”时定位到宿舍区 */
private slots:
    void onAddRoom();
    void onUpdateRoom();
    void onDeleteRoom();
    void onSaveConfig();
    void onSelectRoom();
private:
    QTableWidget *m_table;
    QComboBox *m_roomSel;
    QLineEdit *m_no, *m_building, *m_capacity, *m_wp, *m_ep, *m_ratio;
    QComboBox *m_cfgRoom;
    QLineEdit *m_cfgWp, *m_cfgEp, *m_cfgRatio;
};

class PageMembers : public C6Page
{
    Q_OBJECT
public:
    explicit PageMembers(QWidget *parent = nullptr);
    void refresh() override;
    void resetRoom() override;
private slots:
    void onAddStudent();
    void onDeleteStudent();
    void onAddAppliance();
    void onDeleteAppliance();
    void onQueryPresence();
    void onSelectStudent(int row, int col);
    void onSelectApplianceRow(int row, int col);
    void onSwitchView(int idx);
signals:
    void jumpToPresence(const QString &id);
private:
    void refreshApplianceDetail(const QString &id);
    QComboBox *m_roomSel;
    QTableWidget *m_table;
    QTableWidget *m_appTable;
    QTableWidget *m_allAppTable;
    QStackedWidget *m_views;
    QPushButton *m_viewMembers, *m_viewApps;
    QLineEdit *m_id, *m_name, *m_bed;
    QLineEdit *m_appId, *m_appName, *m_power, *m_hours;
    QLabel *m_kpiStudents, *m_kpiAppliances, *m_kpiPower;
    QLabel *m_kpiKwh, *m_kpiFee, *m_detailTitle;
    QString m_selectedId;
};

class PagePresence : public C6Page
{
    Q_OBJECT
public:
    explicit PagePresence(QWidget *parent = nullptr);
    void refresh() override;
    void resetRoom() override;
    void selectStudent(const QString &id);
private slots:
    void onLoad();
    void onDayToggled();
    void onAllOn();
    void onAllOff();
    void onAddSpan();
    void onDeleteSpan();
    void onViewChanged();
    void onMonthChanged();
    void onScanCheckIn(const QString &input, const QString &mode);
private:
    QComboBox *m_roomSel, *m_studentSel, *m_monthCombo, *m_viewToggle;
    QLabel *m_days;
    QLabel *m_kpiDays, *m_kpiRate, *m_kpiSpans, *m_kpiFull;
    QToolButton *m_daysBtn[32];
    QSpinBox *m_spanStart, *m_spanEnd;
    QListWidget *m_spanList;      /* 当前学生该月离宿区间列表 */
    QLineEdit *m_scanInput;       /* 扫码签到：学号或二维码令牌 */
    QLabel *m_scanStatus, *m_scanDetail;
    QListWidget *m_scanLog;       /* 最近签到记录（内存，不新增CSV） */
    QFrame *m_calCard, *m_spanCard, *m_scanCard;
    QPushButton *m_batchBtn;      /* 管理员一键给签 */
    QLabel *m_viewLabel;
    QStackedWidget *m_views;      /* 成员总览 / 单人编辑 */
    QScrollArea *m_overviewArea;
    QFrame *m_editArea;
    QGridLayout *m_calGrid;       /* 单人日历 7 列网格 */
    QString m_currentId;
};

class PageReading : public C6Page
{
    Q_OBJECT
public:
    explicit PageReading(QWidget *parent = nullptr);
    void refresh() override;
    void resetRoom() override;
private slots:
    void onSave();
    void onLoadPrev();
    void onPreview();
private:
    QComboBox *m_roomSel;
    QLineEdit *m_month, *m_w0, *m_w1, *m_e0, *m_e1;
    QLabel *m_hint;
    QLabel *m_preview;
};

class PageBills : public C6Page
{
    Q_OBJECT
public:
    explicit PageBills(QWidget *parent = nullptr);
    void refresh() override;
    void resetRoom() override;
signals:
    void compareRequested();      /* 快捷跳转到算法对比页 */
private slots:
    void onGenerate();
    void onQuery();
    void onPay();
    void onExport();
    void onExportCsv();
    void onPrintNotice();
private:
    QComboBox *m_roomSel, *m_viewMode, *m_statusFilter;
    QLineEdit *m_month;
    QTableWidget *m_table;
    QProgressBar *m_payBar;
    QLabel *m_summary;
    QLabel *m_kpiWater, *m_kpiElec, *m_kpiTotal, *m_kpiPaid;
};

class PageCompare : public C6Page
{
    Q_OBJECT
public:
    explicit PageCompare(QWidget *parent = nullptr);
    void refresh() override;
    void resetRoom() override;
private slots:
    void onRefresh();
private:
    QComboBox *m_roomSel;
    QLineEdit *m_month;
    QTableWidget *m_table;
    QLabel *m_summary;
};

class PagePersonal : public C6Page
{
    Q_OBJECT
public:
    explicit PagePersonal(QWidget *parent = nullptr);
    ~PagePersonal() override;
    void refresh() override;
    void resetRoom() override;
private slots:
    void onRefresh();
private:
    QComboBox *m_studentSel;
    QComboBox *m_roomSel;
    QChartView *m_chart, *m_waterChart, *m_elecChart, *m_roomWaterChart;
    QLabel *m_summary;
};

class PageCharts : public C6Page
{
    Q_OBJECT
public:
    explicit PageCharts(QWidget *parent = nullptr);
    ~PageCharts() override;
    void refresh() override;
    void resetRoom() override;
private slots:
    void onRefresh();
    void onMonthChanged();
private:
    QComboBox *m_roomSel;
    QComboBox *m_month;
    QLabel *m_kpiWater, *m_kpiElec, *m_kpiTotal, *m_kpiPaid;
    QTabWidget *m_tabs;
    QChartView *m_stacked;        /* 成员费用三池堆叠柱 */
    QChartView *m_donut;          /* 三池费用环形图 */
    QChartView *m_trend;          /* 近 6 月三折线 */
    QChartView *m_rooms;          /* 宿舍横向对比 */
    QChartView *m_presence;       /* 在宿天数与费用双轴 */
    QLabel *m_hint;
};

class PageSystem : public C6Page
{
    Q_OBJECT
public:
    explicit PageSystem(QWidget *parent = nullptr);
    void refresh() override;
    void resetRoom() override;
private slots:
    void onBackup();
    void onRestore();
    void onSwitchRoom();
    void onDemo();
    void onCheckData();
private:
    QComboBox *m_roomSel;
    QLabel *m_status;
};

#endif
