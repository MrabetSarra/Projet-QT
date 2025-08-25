#include "calendardialog.h"
#include <QGridLayout>
#include <QSplitter>
#include <QGroupBox>
#include <QMessageBox>
#include <QHeaderView>
#include <QPainter>
#include <QBrush>
#include <QPen>
#include <QFont>
#include <QApplication>
#include <QPaintEvent>
#include <QStylePainter>

// ModernCalendarWidget Implementation
ModernCalendarWidget::ModernCalendarWidget(QWidget *parent)
    : QCalendarWidget(parent)
{
    setupFormats();

    // Connect signals
    connect(this, &QCalendarWidget::clicked, this, &ModernCalendarWidget::onDateClicked);
    connect(this, &QCalendarWidget::activated, this, &ModernCalendarWidget::dateDoubleClicked);

    // Styling
    setStyleSheet(R"(
        QCalendarWidget {
            background-color: white;
            border: 1px solid #e0e0e0;
            border-radius: 8px;
        }
        QCalendarWidget QWidget {
            background-color: white;
        }
        QCalendarWidget QAbstractItemView {
            background-color: white;
            selection-background-color: #3498db;
            selection-color: white;
            border: none;
        }
        QCalendarWidget QAbstractItemView:enabled {
            color: #2c3e50;
            font-size: 12px;
        }
        QCalendarWidget QMenu {
            background-color: white;
            border: 1px solid #bdc3c7;
        }
        QCalendarWidget QToolButton {
            background-color: transparent;
            border: none;
            color: #2c3e50;
            font-weight: bold;
            padding: 5px;
        }
        QCalendarWidget QToolButton:hover {
            background-color: #ecf0f1;
            border-radius: 4px;
        }
        QCalendarWidget QTableView {
            gridline-color: #ecf0f1;
        }
    )");
}

void ModernCalendarWidget::setupFormats()
{
    // Command date format
    commandDateFormat.setBackground(QBrush(QColor(52, 152, 219, 100)));
    commandDateFormat.setForeground(QBrush(QColor(44, 62, 80)));
    commandDateFormat.setProperty(QTextFormat::FontWeight, QFont::Bold);

    // Today format
    todayFormat.setBackground(QBrush(QColor(46, 204, 113, 150)));
    todayFormat.setForeground(QBrush(Qt::white));
    todayFormat.setProperty(QTextFormat::FontWeight, QFont::Bold);

    // Selected format
    selectedFormat.setBackground(QBrush(QColor(52, 152, 219)));
    selectedFormat.setForeground(QBrush(Qt::white));
    selectedFormat.setProperty(QTextFormat::FontWeight, QFont::Bold);
}

void ModernCalendarWidget::setCommandDates(const QMap<QDate, QList<CommandData>> &commands)
{
    commandsByDate = commands;

    // Apply date formats
    for (auto it = commandsByDate.begin(); it != commandsByDate.end(); ++it)
    {
        setDateTextFormat(it.key(), commandDateFormat);
    }

    // Set today's format
    QDate today = QDate::currentDate();
    if (commandsByDate.contains(today))
    {
        setDateTextFormat(today, todayFormat);
    }

    update();
}

void ModernCalendarWidget::refreshCommandData()
{
    Command commandManager;
    auto commands = commandManager.getCommands();

    // Clear previous formats
    for (auto it = commandsByDate.begin(); it != commandsByDate.end(); ++it)
    {
        setDateTextFormat(it.key(), QTextCharFormat());
    }

    commandsByDate.clear();
    for (const auto &command : commands)
    {
        commandsByDate[command.dateCommande].append(command);
    }

    // Apply new formats
    setCommandDates(commandsByDate);
}

void ModernCalendarWidget::onDateClicked(const QDate &date)
{
    emit commandRequested(date);
}

int ModernCalendarWidget::getCommandCountForDate(const QDate &date) const
{
    return commandsByDate.value(date).size();
}

QString ModernCalendarWidget::getStatusColorForDate(const QDate &date) const
{
    if (!commandsByDate.contains(date))
        return "";

    const auto &commands = commandsByDate[date];
    bool hasCompleted = false;
    bool hasPending = false;
    bool hasCancelled = false;

    for (const auto &command : commands)
    {
        if (command.statut == "Livré")
            hasCompleted = true;
        else if (command.statut == "En attente")
            hasPending = true;
        else if (command.statut == "Annulé")
            hasCancelled = true;
    }

    if (hasCompleted && !hasPending && !hasCancelled)
        return "#2ecc71"; // Green
    if (hasCancelled)
        return "#e74c3c"; // Red
    if (hasPending)
        return "#f39c12"; // Orange
    return "#3498db";     // Blue
}

void ModernCalendarWidget::paintEvent(QPaintEvent *event)
{
    // Call parent implementation first
    QCalendarWidget::paintEvent(event);

    // Add custom painting for command indicators
    QPainter painter(this);
    drawCommandIndicators(painter);
}

void ModernCalendarWidget::drawCommandIndicators(QPainter &painter)
{
    painter.setRenderHint(QPainter::Antialiasing);

    // Get calendar's table view
    QAbstractItemView *tableView = findChild<QAbstractItemView *>();
    if (!tableView)
        return;

    // Calculate cell dimensions
    int cellWidth = tableView->width() / 7;
    int cellHeight = tableView->height() / 6;

    QDate firstDate = QDate(yearShown(), monthShown(), 1);
    QDate startDate = firstDate.addDays(-firstDate.dayOfWeek() + 1);

    for (int week = 0; week < 6; ++week)
    {
        for (int day = 0; day < 7; ++day)
        {
            QDate currentDate = startDate.addDays(week * 7 + day);

            if (commandsByDate.contains(currentDate))
            {
                int commandCount = getCommandCountForDate(currentDate);
                QString statusColor = getStatusColorForDate(currentDate);

                // Calculate dot position
                int x = tableView->x() + day * cellWidth + cellWidth - 15;
                int y = tableView->y() + week * cellHeight + 5;

                // Draw command indicator dot
                QRect dotRect(x, y, 8, 8);
                painter.setBrush(QBrush(QColor(statusColor)));
                painter.setPen(QPen(Qt::white, 1));
                painter.drawEllipse(dotRect);

                // Draw command count if more than 1
                if (commandCount > 1)
                {
                    painter.setPen(QPen(Qt::white));
                    painter.setFont(QFont("Arial", 6, QFont::Bold));
                    painter.drawText(dotRect, Qt::AlignCenter, QString::number(commandCount));
                }
            }
        }
    }
}

// CalendarDialog Implementation
CalendarDialog::CalendarDialog(QWidget *parent)
    : QDialog(parent), commandForm(nullptr)
{
    setupUI();
    refreshCalendar();

    // Set initial date to today
    currentSelectedDate = QDate::currentDate();
    calendar->setSelectedDate(currentSelectedDate);
    onDateSelected(currentSelectedDate);
}

void CalendarDialog::setupUI()
{
    setWindowTitle("📅 Calendrier des Commandes");
    setModal(true);
    resize(1000, 700);

    // Main layout
    QVBoxLayout *mainLayout = new QVBoxLayout(this);

    // Header with navigation
    QWidget *headerWidget = new QWidget();
    QHBoxLayout *headerLayout = new QHBoxLayout(headerWidget);

    btnPrevMonth = new QPushButton("◀");
    btnPrevMonth->setFixedSize(30, 30);
    monthYearLabel = new QLabel();
    monthYearLabel->setAlignment(Qt::AlignCenter);
    btnNextMonth = new QPushButton("▶");
    btnNextMonth->setFixedSize(30, 30);
    btnToday = new QPushButton("Aujourd'hui");

    headerLayout->addWidget(btnPrevMonth);
    headerLayout->addWidget(monthYearLabel, 1);
    headerLayout->addWidget(btnNextMonth);
    headerLayout->addStretch();
    headerLayout->addWidget(btnToday);

    mainLayout->addWidget(headerWidget);

    // Content splitter
    QSplitter *splitter = new QSplitter(Qt::Horizontal);

    // Calendar widget
    calendar = new ModernCalendarWidget();
    calendar->setMinimumSize(500, 400);
    splitter->addWidget(calendar);

    // Right panel for selected date info
    QWidget *rightPanel = new QWidget();
    rightPanel->setMinimumWidth(300);
    QVBoxLayout *rightLayout = new QVBoxLayout(rightPanel);

    // Selected date info
    QGroupBox *dateGroup = new QGroupBox("Date Sélectionnée");
    QVBoxLayout *dateLayout = new QVBoxLayout(dateGroup);

    selectedDateLabel = new QLabel();
    selectedDateLabel->setStyleSheet("font-size: 16px; font-weight: bold; color: #2c3e50; padding: 10px;");
    dateLayout->addWidget(selectedDateLabel);

    rightLayout->addWidget(dateGroup);

    // Commands list
    QGroupBox *commandsGroup = new QGroupBox("Commandes du Jour");
    QVBoxLayout *commandsLayout = new QVBoxLayout(commandsGroup);

    commandsList = new QListWidget();
    commandsList->setAlternatingRowColors(true);
    commandsLayout->addWidget(commandsList);

    // Action buttons
    QHBoxLayout *buttonLayout = new QHBoxLayout();
    btnAddCommand = new QPushButton("➕ Ajouter");
    btnEditCommand = new QPushButton("✏️ Modifier");
    btnDeleteCommand = new QPushButton("🗑️ Supprimer");

    btnEditCommand->setEnabled(false);
    btnDeleteCommand->setEnabled(false);

    buttonLayout->addWidget(btnAddCommand);
    buttonLayout->addWidget(btnEditCommand);
    buttonLayout->addWidget(btnDeleteCommand);
    commandsLayout->addLayout(buttonLayout);

    rightLayout->addWidget(commandsGroup);
    rightLayout->addStretch();

    splitter->addWidget(rightPanel);
    splitter->setSizes({600, 400});
    mainLayout->addWidget(splitter);

    // Close button
    QHBoxLayout *closeLayout = new QHBoxLayout();
    closeLayout->addStretch();
    btnClose = new QPushButton("Fermer");
    closeLayout->addWidget(btnClose);
    mainLayout->addLayout(closeLayout);

    // Connect signals
    connect(calendar, &ModernCalendarWidget::clicked, this, &CalendarDialog::onDateSelected);
    connect(calendar, &ModernCalendarWidget::dateDoubleClicked, this, &CalendarDialog::onAddCommandForDate);
    connect(btnAddCommand, &QPushButton::clicked, this, &CalendarDialog::onAddCommandForDate);
    connect(btnEditCommand, &QPushButton::clicked, this, &CalendarDialog::onEditCommand);
    connect(btnDeleteCommand, &QPushButton::clicked, this, &CalendarDialog::onDeleteCommand);
    connect(btnToday, &QPushButton::clicked, this, &CalendarDialog::onTodayClicked);
    connect(btnPrevMonth, &QPushButton::clicked, this, &CalendarDialog::onPreviousMonth);
    connect(btnNextMonth, &QPushButton::clicked, this, &CalendarDialog::onNextMonth);
    connect(btnClose, &QPushButton::clicked, this, &QDialog::accept);
    connect(commandsList, &QListWidget::itemSelectionChanged, this, &CalendarDialog::updateCommandsList);
    connect(commandsList, &QListWidget::itemDoubleClicked, this, &CalendarDialog::onCommandDoubleClicked);

    // Styling
    styleCalendarNavigation();
    updateMonthYearLabel();
}

void CalendarDialog::styleCalendarNavigation()
{
    QString buttonStyle = R"(
        QPushButton {
            background: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 #3498db, stop:1 #2980b9);
            color: white;
            border: none;
            border-radius: 6px;
            font-weight: bold;
            padding: 8px 16px;
        }
        QPushButton:hover {
            background: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 #5dade2, stop:1 #3498db);
        }
        QPushButton:pressed {
            background: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 #2980b9, stop:1 #21618c);
        }
        QPushButton:disabled {
            background: #bdc3c7;
            color: #7f8c8d;
        }
    )";

    btnAddCommand->setStyleSheet(buttonStyle);
    btnEditCommand->setStyleSheet(buttonStyle);
    btnDeleteCommand->setStyleSheet(buttonStyle);
    btnToday->setStyleSheet(buttonStyle);
    btnClose->setStyleSheet(buttonStyle);

    btnPrevMonth->setStyleSheet(buttonStyle);
    btnNextMonth->setStyleSheet(buttonStyle);

    monthYearLabel->setStyleSheet("font-size: 18px; font-weight: bold; color: #2c3e50;");

    commandsList->setStyleSheet(R"(
        QListWidget {
            border: 1px solid #bdc3c7;
            border-radius: 6px;
            background-color: white;
            alternate-background-color: #f8f9fa;
        }
        QListWidget::item {
            padding: 8px;
            border-bottom: 1px solid #ecf0f1;
        }
        QListWidget::item:selected {
            background-color: #3498db;
            color: white;
        }
        QListWidget::item:hover {
            background-color: #ecf0f1;
        }
    )");
}

void CalendarDialog::refreshCalendar()
{
    calendar->refreshCommandData();
    if (currentSelectedDate.isValid())
    {
        loadCommandsForDate(currentSelectedDate);
    }
}

void CalendarDialog::onDateSelected(const QDate &date)
{
    currentSelectedDate = date;
    updateSelectedDateLabel(date);
    loadCommandsForDate(date);
}

void CalendarDialog::updateSelectedDateLabel(const QDate &date)
{
    QString dateText = date.toString("dddd dd MMMM yyyy");
    selectedDateLabel->setText(dateText);
}

void CalendarDialog::updateMonthYearLabel()
{
    QDate currentMonth = calendar->selectedDate();
    monthYearLabel->setText(currentMonth.toString("MMMM yyyy"));
}

void CalendarDialog::loadCommandsForDate(const QDate &date)
{
    commandsList->clear();

    auto commands = commandManager.getCommands(date, date);

    for (const auto &command : commands)
    {
        QListWidgetItem *item = createCommandItem(command);
        commandsList->addItem(item);
    }

    updateCommandsList();
}

QListWidgetItem *CalendarDialog::createCommandItem(const CommandData &command)
{
    QListWidgetItem *item = new QListWidgetItem();

    QString statusIcon;
    QString statusColor;

    if (command.statut == "En attente")
    {
        statusIcon = "⏳";
        statusColor = "#f39c12";
    }
    else if (command.statut == "En cours")
    {
        statusIcon = "🚛";
        statusColor = "#3498db";
    }
    else if (command.statut == "Livré")
    {
        statusIcon = "✅";
        statusColor = "#2ecc71";
    }
    else if (command.statut == "Annulé")
    {
        statusIcon = "❌";
        statusColor = "#e74c3c";
    }

    QString text = QString("%1 Commande #%2 - %3\n💰 %4 € | 📍 %5")
                       .arg(statusIcon)
                       .arg(command.id)
                       .arg(command.clientName)
                       .arg(QString::number(command.montant, 'f', 2))
                       .arg(command.adresseLivraison);

    item->setText(text);
    item->setData(Qt::UserRole, command.id);

    // Set color based on status
    QFont font = item->font();
    font.setPointSize(10);
    item->setFont(font);

    return item;
}

void CalendarDialog::updateCommandsList()
{
    bool hasSelection = !commandsList->selectedItems().isEmpty();
    btnEditCommand->setEnabled(hasSelection);
    btnDeleteCommand->setEnabled(hasSelection);
}

void CalendarDialog::onAddCommandForDate()
{
    if (!commandForm)
    {
        commandForm = new CommandForm(this);
        connect(commandForm, &QDialog::finished, this, &CalendarDialog::onCommandFormClosed);
    }

    commandForm->setMode(CommandForm::Add);
    commandForm->setInitialDate(currentSelectedDate);
    commandForm->exec();
}

void CalendarDialog::onEditCommand()
{
    auto selectedItems = commandsList->selectedItems();
    if (selectedItems.isEmpty())
        return;

    int commandId = selectedItems.first()->data(Qt::UserRole).toInt();

    if (!commandForm)
    {
        commandForm = new CommandForm(this);
        connect(commandForm, &QDialog::finished, this, &CalendarDialog::onCommandFormClosed);
    }

    commandForm->setMode(CommandForm::Edit);
    commandForm->loadCommand(commandId);
    commandForm->exec();
}

void CalendarDialog::onDeleteCommand()
{
    auto selectedItems = commandsList->selectedItems();
    if (selectedItems.isEmpty())
        return;

    int commandId = selectedItems.first()->data(Qt::UserRole).toInt();

    int ret = QMessageBox::question(this, "Confirmation",
                                    "Êtes-vous sûr de vouloir supprimer cette commande?",
                                    QMessageBox::Yes | QMessageBox::No);

    if (ret == QMessageBox::Yes)
    {
        if (commandManager.deleteCommand(commandId))
        {
            refreshCalendar();
            emit commandsChanged();
        }
    }
}

void CalendarDialog::onCommandDoubleClicked()
{
    onEditCommand();
}

void CalendarDialog::onTodayClicked()
{
    QDate today = QDate::currentDate();
    calendar->setSelectedDate(today);
    onDateSelected(today);
    updateMonthYearLabel();
}

void CalendarDialog::onPreviousMonth()
{
    QDate current = calendar->selectedDate();
    QDate previous = current.addMonths(-1);
    calendar->setSelectedDate(previous);
    updateMonthYearLabel();
}

void CalendarDialog::onNextMonth()
{
    QDate current = calendar->selectedDate();
    QDate next = current.addMonths(1);
    calendar->setSelectedDate(next);
    updateMonthYearLabel();
}

void CalendarDialog::onCommandFormClosed()
{
    refreshCalendar();
    emit commandsChanged();
}
