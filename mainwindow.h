#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QStandardItemModel>
#include <QMessageBox>
#include <QFileDialog>
#include <QTimer>
#include <QDate>
#include "client.h"
#include "command.h"

QT_BEGIN_NAMESPACE
namespace Ui
{
    class MainWindow;
}
QT_END_NAMESPACE

class ClientForm;
class CommandForm;
class ChartStatsDialog;
class CalendarDialog;

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private slots:
    // Navigation slots
    void onDashboardClicked();
    void onClientsClicked();
    void onCommandsClicked();
    void onReportsClicked();
    void onSettingsClicked();

    // Client slots
    void onAddClient();
    void onEditClient();
    void onDeleteClient();
    void onImportExcel();
    void onExportExcel();
    void onSearchClient();
    void onSortClient();

    // Command slots
    void onAddCommand();
    void onEditCommand();
    void onDeleteCommand();
    void onFilterCommands();
    void onShowChartStats();
    void onShowCalendar(); // Add this method

    // Refresh methods
    void refreshClientsTable();
    void refreshCommandsTable();
    void refreshDashboard();
    void updateDateTime();

private:
    Ui::MainWindow *ui;

    // Models
    QStandardItemModel *clientModel;
    QStandardItemModel *commandModel;
    QStandardItemModel *recentActivityModel;

    // Business logic
    Client clientManager;
    Command commandManager;

    // Forms
    ClientForm *clientForm;
    CommandForm *commandForm;
    ChartStatsDialog *chartStatsDialog;
    CalendarDialog *calendarDialog; // Add this

    // Timer for updates
    QTimer *refreshTimer;
    QTimer *dateTimeTimer;

    // Helper methods
    void setupModels();
    void setupConnections();
    void setupStyles();
    void setupNavigation();
    void loadClients();
    void loadCommands();
    void loadDashboardStats();
    void loadRecentActivity();
    QList<ClientData> getFilteredClients();
    QList<CommandData> getFilteredCommands();
    void updateSidebarSelection(const QString &selectedButton);
};

#endif // MAINWINDOW_H
