#include "mainwindow.h"
#include "ui_mainwindow.h"
#include "clientform.h"
#include "commandform.h"
#include "chartstatsdialog.h"
#include "calendardialog.h"
#include <QHeaderView>
#include <QMessageBox>
#include <QFileDialog>
#include <QStandardPaths>
#include <QTimer>
#include <QDateTime>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent), ui(new Ui::MainWindow), clientModel(new QStandardItemModel(this)), commandModel(new QStandardItemModel(this)), recentActivityModel(new QStandardItemModel(this)), clientForm(nullptr), commandForm(nullptr), chartStatsDialog(nullptr), calendarDialog(nullptr)
{
    ui->setupUi(this);
    setupModels();
    setupConnections();
    setupStyles();
    setupNavigation();

    // Setup timers
    refreshTimer = new QTimer(this);
    connect(refreshTimer, &QTimer::timeout, this, &MainWindow::refreshDashboard);
    refreshTimer->start(30000); // Refresh every 30 seconds

    dateTimeTimer = new QTimer(this);
    connect(dateTimeTimer, &QTimer::timeout, this, &MainWindow::updateDateTime);
    dateTimeTimer->start(1000); // Update every second

    // Initial load
    loadClients();
    loadCommands();
    refreshDashboard();
    updateDateTime();

    // Show dashboard by default
    ui->stackedWidget->setCurrentIndex(0);
}

MainWindow::~MainWindow()
{
    delete ui;
}

void MainWindow::setupModels()
{
    // Client model
    clientModel->setHorizontalHeaderLabels({"ID", "Nom", "Prénom", "Adresse", "Téléphone", "Email"});
    ui->tableViewClients->setModel(clientModel);
    ui->tableViewClients->horizontalHeader()->setStretchLastSection(true);
    ui->tableViewClients->setSelectionBehavior(QAbstractItemView::SelectRows);

    // Command model
    commandModel->setHorizontalHeaderLabels({"ID", "Client", "Date", "Adresse Livraison", "Statut", "Montant"});
    ui->tableViewCommands->setModel(commandModel);
    ui->tableViewCommands->horizontalHeader()->setStretchLastSection(true);
    ui->tableViewCommands->setSelectionBehavior(QAbstractItemView::SelectRows);

    // Recent activity model
    recentActivityModel->setHorizontalHeaderLabels({"Type", "Description", "Date"});
    ui->recentActivityTable->setModel(recentActivityModel);
    ui->recentActivityTable->horizontalHeader()->setStretchLastSection(false);

    // Set custom column widths for recent activity - make description much wider
    ui->recentActivityTable->setColumnWidth(0, 60);  // Type column - very narrow
    ui->recentActivityTable->setColumnWidth(1, 600); // Description column - much wider
    ui->recentActivityTable->setColumnWidth(2, 130); // Date column - compact

    // Initialize date filters to not filter by default
    ui->dateEditStart->setDate(QDate::currentDate().addYears(-1));
    ui->dateEditEnd->setDate(QDate::currentDate().addYears(1));
    ui->dateEditStart->setSpecialValueText("Aucune date");
    ui->dateEditEnd->setSpecialValueText("Aucune date");
}

void MainWindow::setupConnections()
{
    // Navigation connections
    connect(ui->btnDashboard, &QPushButton::clicked, this, &MainWindow::onDashboardClicked);
    connect(ui->btnClients, &QPushButton::clicked, this, &MainWindow::onClientsClicked);
    connect(ui->btnCommands, &QPushButton::clicked, this, &MainWindow::onCommandsClicked);
    connect(ui->btnReports, &QPushButton::clicked, this, &MainWindow::onReportsClicked);
    connect(ui->btnSettings, &QPushButton::clicked, this, &MainWindow::onSettingsClicked);

    // Client connections
    connect(ui->btnAddClient, &QPushButton::clicked, this, &MainWindow::onAddClient);
    connect(ui->btnEditClient, &QPushButton::clicked, this, &MainWindow::onEditClient);
    connect(ui->btnDeleteClient, &QPushButton::clicked, this, &MainWindow::onDeleteClient);
    connect(ui->btnExportExcel, &QPushButton::clicked, this, &MainWindow::onExportExcel);
    connect(ui->lineEditSearchClient, &QLineEdit::textChanged, this, &MainWindow::onSearchClient);
    connect(ui->comboSortClient, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &MainWindow::onSortClient);

    // Command connections
    connect(ui->btnAddCommand, &QPushButton::clicked, this, &MainWindow::onAddCommand);
    connect(ui->btnEditCommand, &QPushButton::clicked, this, &MainWindow::onEditCommand);
    connect(ui->btnDeleteCommand, &QPushButton::clicked, this, &MainWindow::onDeleteCommand);
    connect(ui->btnFilterCommands, &QPushButton::clicked, this, &MainWindow::onFilterCommands);
    connect(ui->btnChartStats, &QPushButton::clicked, this, &MainWindow::onShowChartStats);
    connect(ui->btnCalendar, &QPushButton::clicked, this, &MainWindow::onShowCalendar);
}

void MainWindow::setupStyles()
{
    QString style = R"(
        /* Main Window */
        QMainWindow {
            background-color: #f8f9fa;
        }

        /* Sidebar */
        #sidebarWidget {
            background: qlineargradient(x1:0, y1:0, x2:1, y2:1, stop:0 #2c3e50, stop:1 #34495e);
            border: none;
        }

        #logoWidget {
            background-color: rgba(0,0,0,0.2);
            border-bottom: 1px solid rgba(255,255,255,0.1);
        }

        #logoLabel {
            color: white;
            font-size: 18px;
            font-weight: bold;
            padding: 10px;
        }

        /* Sidebar Buttons */
        #sidebarWidget QPushButton {
            background-color: transparent;
            color: #ecf0f1;
            border: none;
            padding: 15px 20px;
            text-align: left;
            font-size: 14px;
            font-weight: 500;
        }

        #sidebarWidget QPushButton:hover {
            background-color: rgba(255,255,255,0.1);
            border-left: 3px solid #3498db;
        }

        #sidebarWidget QPushButton:checked {
            background-color: rgba(52,152,219,0.3);
            border-left: 3px solid #3498db;
            color: white;
        }

        /* Stats Widgets */
        #clientStatsWidget, #commandStatsWidget, #pendingStatsWidget, #revenueStatsWidget {
            background: white;
            border: 1px solid #e9ecef;
            border-radius: 8px;
            margin: 10px;
            min-height: 120px;
        }

        #clientStatsWidget:hover, #commandStatsWidget:hover, #pendingStatsWidget:hover, #revenueStatsWidget:hover {
            box-shadow: 0 4px 12px rgba(0,0,0,0.1);
            transform: translateY(-2px);
        }

        /* Stats Icons */
        QLabel[objectName*="StatsIcon"] {
            font-size: 32px;
            margin: 10px;
        }

        /* Stats Numbers */
        QLabel[objectName*="StatsNumber"] {
            font-size: 24px;
            font-weight: bold;
            color: #2c3e50;
            margin: 5px;
        }

        /* Stats Labels */
        QLabel[objectName*="StatsLabel"] {
            color: #7f8c8d;
            font-size: 12px;
            font-weight: 500;
            margin: 5px;
        }

        /* Header */
        #headerWidget {
            background: white;
            border-bottom: 1px solid #e9ecef;
            margin-bottom: 20px;
        }

        #titleLabel {
            font-size: 24px;
            font-weight: bold;
            color: #2c3e50;
            padding: 15px;
        }

        #dateLabel {
            color: #7f8c8d;
            font-size: 14px;
            padding: 15px;
        }

        /* Content Area */
        #recentActivityWidget {
            background: white;
            border: 1px solid #e9ecef;
            border-radius: 8px;
            margin: 10px;
            padding: 20px;
        }

        #recentActivityTitle {
            font-size: 18px;
            font-weight: bold;
            color: #2c3e50;
            margin-bottom: 15px;
        }

        /* Action Buttons */
        QPushButton {
            background: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 #3498db, stop:1 #2980b9);
            color: white;
            border: none;
            padding: 10px 20px;
            border-radius: 6px;
            font-weight: 600;
            min-width: 120px;
        }

        QPushButton:hover {
            background: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 #5dade2, stop:1 #3498db);
            transform: translateY(-1px);
        }

        QPushButton:pressed {
            background: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 #2980b9, stop:1 #21618c);
        }

        /* Input Fields */
        QLineEdit, QComboBox, QDateEdit {
            padding: 8px 12px;
            border: 2px solid #e9ecef;
            border-radius: 6px;
            background-color: white;
            font-size: 14px;
        }

        QLineEdit:focus, QComboBox:focus, QDateEdit:focus {
            border-color: #3498db;
            outline: none;
        }

        /* Tables */
        QTableView {
            gridline-color: #e9ecef;
            background-color: white;
            alternate-background-color: #f8f9fa;
            border: 1px solid #e9ecef;
            border-radius: 6px;
        }

        QHeaderView::section {
            background: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 #ecf0f1, stop:1 #d5dbdb);
            padding: 12px;
            border: none;
            font-weight: bold;
            color: #2c3e50;
        }

        QTableView::item {
            padding: 8px;
            border-bottom: 1px solid #e9ecef;
        }

        QTableView::item:selected {
            background-color: #3498db;
            color: white;
        }
    )";
    this->setStyleSheet(style);
}

void MainWindow::setupNavigation()
{
    // Make sidebar buttons checkable
    ui->btnDashboard->setCheckable(true);
    ui->btnClients->setCheckable(true);
    ui->btnCommands->setCheckable(true);
    ui->btnReports->setCheckable(true);
    ui->btnSettings->setCheckable(true);

    // Set dashboard as default
    ui->btnDashboard->setChecked(true);
}

// Navigation slots
void MainWindow::onDashboardClicked()
{
    ui->stackedWidget->setCurrentIndex(0);
    updateSidebarSelection("btnDashboard");
    refreshDashboard();
}

void MainWindow::onClientsClicked()
{
    ui->stackedWidget->setCurrentIndex(1);
    updateSidebarSelection("btnClients");
    refreshClientsTable();
}

void MainWindow::onCommandsClicked()
{
    ui->stackedWidget->setCurrentIndex(2);
    updateSidebarSelection("btnCommands");
    refreshCommandsTable();
}

void MainWindow::onReportsClicked()
{
    updateSidebarSelection("btnReports");
    QMessageBox::information(this, "Rapports", "Module Rapports - À venir bientôt!");
}

void MainWindow::onSettingsClicked()
{
    updateSidebarSelection("btnSettings");
    QMessageBox::information(this, "Paramètres", "Module Paramètres - À venir bientôt!");
}

void MainWindow::updateSidebarSelection(const QString &selectedButton)
{
    ui->btnDashboard->setChecked(selectedButton == "btnDashboard");
    ui->btnClients->setChecked(selectedButton == "btnClients");
    ui->btnCommands->setChecked(selectedButton == "btnCommands");
    ui->btnReports->setChecked(selectedButton == "btnReports");
    ui->btnSettings->setChecked(selectedButton == "btnSettings");
}

void MainWindow::refreshDashboard()
{
    loadDashboardStats();
    loadRecentActivity();
}

void MainWindow::loadDashboardStats()
{
    // Load client stats
    auto clients = clientManager.getClients();
    ui->clientStatsNumber->setText(QString::number(clients.size()));

    // Load command stats
    auto commands = commandManager.getCommands();
    ui->commandStatsNumber->setText(QString::number(commands.size()));

    // Load pending commands
    int pendingCount = commandManager.getCommandCountByStatus("En attente");
    ui->pendingStatsNumber->setText(QString::number(pendingCount));

    // Load revenue
    double totalRevenue = commandManager.getTotalAmount();
    ui->revenueStatsNumber->setText(QString::number(totalRevenue, 'f', 2) + " €");
}

void MainWindow::loadRecentActivity()
{
    recentActivityModel->clear();
    recentActivityModel->setHorizontalHeaderLabels({"Type", "Description", "Date"});

    // Get recent commands (last 10)
    auto commands = commandManager.getCommands();
    int count = 0;
    for (const auto &command : commands)
    {
        if (count >= 10)
            break;

        QList<QStandardItem *> row;
        row << new QStandardItem("📋");
        row << new QStandardItem(QString("Commande #%1 - %2").arg(command.id).arg(command.clientName));
        row << new QStandardItem(command.dateCommande.toString("dd/MM/yyyy hh:mm"));
        recentActivityModel->appendRow(row);
        count++;
    }
}

void MainWindow::updateDateTime()
{
    QDateTime current = QDateTime::currentDateTime();
    ui->dateLabel->setText(current.toString("dddd dd MMMM yyyy - hh:mm"));
}

void MainWindow::onAddClient()
{
    if (!clientForm)
    {
        clientForm = new ClientForm(this);
    }
    clientForm->setMode(ClientForm::Add);
    if (clientForm->exec() == QDialog::Accepted)
    {
        refreshClientsTable();
    }
}

void MainWindow::onEditClient()
{
    auto selection = ui->tableViewClients->selectionModel()->selectedRows();
    if (selection.isEmpty())
    {
        QMessageBox::warning(this, "Sélection", "Veuillez sélectionner un client à modifier.");
        return;
    }

    int clientId = clientModel->item(selection.first().row(), 0)->text().toInt();
    if (!clientForm)
    {
        clientForm = new ClientForm(this);
    }
    clientForm->setMode(ClientForm::Edit);
    clientForm->loadClient(clientId);
    if (clientForm->exec() == QDialog::Accepted)
    {
        refreshClientsTable();
    }
}

void MainWindow::onDeleteClient()
{
    auto selection = ui->tableViewClients->selectionModel()->selectedRows();
    if (selection.isEmpty())
    {
        QMessageBox::warning(this, "Sélection", "Veuillez sélectionner un client à supprimer.");
        return;
    }

    int ret = QMessageBox::question(this, "Confirmation",
                                    "Êtes-vous sûr de vouloir supprimer ce client?",
                                    QMessageBox::Yes | QMessageBox::No);
    if (ret == QMessageBox::Yes)
    {
        int clientId = clientModel->item(selection.first().row(), 0)->text().toInt();
        if (clientManager.deleteClient(clientId))
        {
            refreshClientsTable();
            refreshCommandsTable(); // Commands might be affected
        }
    }
}

void MainWindow::onExportExcel()
{
    QString fileName = QFileDialog::getSaveFileName(this,
                                                    "Exporter vers Excel/CSV",
                                                    QStandardPaths::standardLocations(QStandardPaths::DocumentsLocation).first() + "/clients.csv",
                                                    "CSV Files (*.csv);;Excel Files (*.xlsx)");

    if (!fileName.isEmpty())
    {
        if (clientManager.exportToExcel(fileName))
        {
            QMessageBox::information(this, "Export", "Export réussi!");
        }
    }
}

void MainWindow::onSearchClient()
{
    refreshClientsTable();
}

void MainWindow::onSortClient()
{
    refreshClientsTable();
}

void MainWindow::onAddCommand()
{
    if (!commandForm)
    {
        commandForm = new CommandForm(this);
    }
    commandForm->setMode(CommandForm::Add);
    if (commandForm->exec() == QDialog::Accepted)
    {
        refreshCommandsTable();
    }
}

void MainWindow::onEditCommand()
{
    auto selection = ui->tableViewCommands->selectionModel()->selectedRows();
    if (selection.isEmpty())
    {
        QMessageBox::warning(this, "Sélection", "Veuillez sélectionner une commande à modifier.");
        return;
    }

    int commandId = commandModel->item(selection.first().row(), 0)->text().toInt();
    if (!commandForm)
    {
        commandForm = new CommandForm(this);
    }
    commandForm->setMode(CommandForm::Edit);
    commandForm->loadCommand(commandId);
    if (commandForm->exec() == QDialog::Accepted)
    {
        refreshCommandsTable();
    }
}

void MainWindow::onDeleteCommand()
{
    auto selection = ui->tableViewCommands->selectionModel()->selectedRows();
    if (selection.isEmpty())
    {
        QMessageBox::warning(this, "Sélection", "Veuillez sélectionner une commande à supprimer.");
        return;
    }

    int ret = QMessageBox::question(this, "Confirmation",
                                    "Êtes-vous sûr de vouloir supprimer cette commande?",
                                    QMessageBox::Yes | QMessageBox::No);
    if (ret == QMessageBox::Yes)
    {
        int commandId = commandModel->item(selection.first().row(), 0)->text().toInt();
        if (commandManager.deleteCommand(commandId))
        {
            refreshCommandsTable();
        }
    }
}

void MainWindow::onFilterCommands()
{
    refreshCommandsTable();
}

void MainWindow::onShowChartStats()
{
    if (!chartStatsDialog)
    {
        chartStatsDialog = new ChartStatsDialog(this);
    }
    chartStatsDialog->refreshCharts();
    chartStatsDialog->exec();
}

void MainWindow::onShowCalendar()
{
    if (!calendarDialog)
    {
        calendarDialog = new CalendarDialog(this);
        connect(calendarDialog, &CalendarDialog::commandsChanged,
                this, &MainWindow::refreshCommandsTable);
        connect(calendarDialog, &CalendarDialog::commandsChanged,
                this, &MainWindow::refreshDashboard);
    }
    calendarDialog->refreshCalendar();
    calendarDialog->exec();
}

void MainWindow::refreshClientsTable()
{
    clientModel->clear();
    clientModel->setHorizontalHeaderLabels({"ID", "Nom", "Prénom", "Adresse", "Téléphone", "Email"});

    auto clients = getFilteredClients();
    for (const auto &client : clients)
    {
        QList<QStandardItem *> row;
        row << new QStandardItem(QString::number(client.id));
        row << new QStandardItem(client.nom);
        row << new QStandardItem(client.prenom);
        row << new QStandardItem(client.adresse);
        row << new QStandardItem(client.telephone);
        row << new QStandardItem(client.email);
        clientModel->appendRow(row);
    }
}

void MainWindow::refreshCommandsTable()
{
    commandModel->clear();
    commandModel->setHorizontalHeaderLabels({"ID", "Client", "Date", "Adresse Livraison", "Statut", "Montant"});

    auto commands = getFilteredCommands();
    for (const auto &command : commands)
    {
        QList<QStandardItem *> row;
        row << new QStandardItem(QString::number(command.id));
        row << new QStandardItem(command.clientName);
        row << new QStandardItem(command.dateCommande.toString("dd/MM/yyyy"));
        row << new QStandardItem(command.adresseLivraison);
        row << new QStandardItem(command.statut);
        row << new QStandardItem(QString::number(command.montant, 'f', 2) + " €");
        commandModel->appendRow(row);
    }
}

void MainWindow::loadClients()
{
    refreshClientsTable();
}

void MainWindow::loadCommands()
{
    refreshCommandsTable();
}

QList<ClientData> MainWindow::getFilteredClients()
{
    QString searchText = ui->lineEditSearchClient->text();
    int sortOption = ui->comboSortClient->currentIndex();
    return clientManager.getClients(searchText, sortOption);
}

QList<CommandData> MainWindow::getFilteredCommands()
{
    QDate startDate = ui->dateEditStart->date();
    QDate endDate = ui->dateEditEnd->date();
    QString status = ui->comboStatusFilter->currentText();
    if (status == "Tous les statuts")
        status = "";

    // Only apply date filter if dates have been explicitly set by user
    // Check if dates are the default dates (which might be invalid or current date)
    QDate defaultDate = QDate::currentDate();
    bool hasStartDate = startDate.isValid() && startDate != defaultDate;
    bool hasEndDate = endDate.isValid() && endDate != defaultDate;

    // If no specific dates set, don't filter by date
    if (!hasStartDate)
        startDate = QDate();
    if (!hasEndDate)
        endDate = QDate();

    return commandManager.getCommands(startDate, endDate, status);
}
