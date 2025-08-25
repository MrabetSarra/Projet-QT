#ifndef CALENDARDIALOG_H
#define CALENDARDIALOG_H

#include <QDialog>
#include <QCalendarWidget>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QListWidget>
#include <QDate>
#include <QMap>
#include <QTimer>
#include <QPainter>
#include <QTextCharFormat>
#include "command.h"
#include "commandform.h"

class ModernCalendarWidget : public QCalendarWidget
{
    Q_OBJECT

public:
    explicit ModernCalendarWidget(QWidget *parent = nullptr);
    void setCommandDates(const QMap<QDate, QList<CommandData>> &commands);
    void refreshCommandData();

protected:
    void paintEvent(QPaintEvent *event) override;

signals:
    void dateDoubleClicked(const QDate &date);
    void commandRequested(const QDate &date);

private slots:
    void onDateClicked(const QDate &date);

private:
    QMap<QDate, QList<CommandData>> commandsByDate;
    QTextCharFormat commandDateFormat;
    QTextCharFormat todayFormat;
    QTextCharFormat selectedFormat;

    void setupFormats();
    int getCommandCountForDate(const QDate &date) const;
    QString getStatusColorForDate(const QDate &date) const;
    void drawCommandIndicators(QPainter &painter);
};

class CalendarDialog : public QDialog
{
    Q_OBJECT

public:
    explicit CalendarDialog(QWidget *parent = nullptr);
    void refreshCalendar();

signals:
    void commandsChanged();

private slots:
    void onDateSelected(const QDate &date);
    void onAddCommandForDate();
    void onEditCommand();
    void onDeleteCommand();
    void onCommandDoubleClicked();
    void onTodayClicked();
    void onPreviousMonth();
    void onNextMonth();
    void onCommandFormClosed();

private:
    ModernCalendarWidget *calendar;
    QLabel *selectedDateLabel;
    QLabel *monthYearLabel;
    QListWidget *commandsList;
    QPushButton *btnAddCommand;
    QPushButton *btnEditCommand;
    QPushButton *btnDeleteCommand;
    QPushButton *btnToday;
    QPushButton *btnPrevMonth;
    QPushButton *btnNextMonth;
    QPushButton *btnClose;

    QDate currentSelectedDate;
    Command commandManager;
    CommandForm *commandForm;

    void setupUI();
    void loadCommandsForDate(const QDate &date);
    void updateSelectedDateLabel(const QDate &date);
    void updateMonthYearLabel();
    void updateCommandsList();
    QListWidgetItem *createCommandItem(const CommandData &command);
    void styleCalendarNavigation();
};

#endif // CALENDARDIALOG_H
