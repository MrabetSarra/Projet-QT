#include "commandform.h"
#include "emailservice.h"
#include "client.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QMessageBox>

CommandForm::CommandForm(QWidget *parent)
    : QDialog(parent), currentMode(Add)
{
    setupUI();
    loadClients();
}

void CommandForm::setupUI()
{
    setModal(true);
    setFixedSize(450, 350);

    // Main layout
    QVBoxLayout *mainLayout = new QVBoxLayout(this);

    // Form layout
    formLayout = new QFormLayout();

    // Form fields
    comboClient = new QComboBox();
    dateEditCommande = new QDateEdit();
    dateEditCommande->setDate(QDate::currentDate());
    dateEditCommande->setDisplayFormat("dd/MM/yyyy");

    lineEditAdresseLivraison = new QLineEdit();

    comboStatut = new QComboBox();
    comboStatut->addItems(commandManager.getStatusList());

    spinBoxMontant = new QDoubleSpinBox();
    spinBoxMontant->setRange(0.0, 999999.99);
    spinBoxMontant->setDecimals(2);
    spinBoxMontant->setSuffix(" €");

    formLayout->addRow("Client *:", comboClient);
    formLayout->addRow("Date Commande *:", dateEditCommande);
    formLayout->addRow("Adresse Livraison *:", lineEditAdresseLivraison);
    formLayout->addRow("Statut *:", comboStatut);
    formLayout->addRow("Montant *:", spinBoxMontant);

    mainLayout->addLayout(formLayout);

    // Buttons
    QHBoxLayout *buttonLayout = new QHBoxLayout();
    btnSave = new QPushButton("Enregistrer");
    btnCancel = new QPushButton("Annuler");

    buttonLayout->addWidget(btnSave);
    buttonLayout->addWidget(btnCancel);
    buttonLayout->addStretch();

    mainLayout->addLayout(buttonLayout);

    // Connections
    connect(btnSave, &QPushButton::clicked, this, &CommandForm::onSave);
    connect(btnCancel, &QPushButton::clicked, this, &CommandForm::onCancel);

    // Styling
    QString style = R"(
        QDialog {
            background-color: #f5f5f5;
        }
        QLineEdit, QComboBox, QDateEdit, QDoubleSpinBox {
            padding: 8px;
            border: 1px solid #d0d0d0;
            border-radius: 4px;
            background-color: white;
        }
        QLineEdit:focus, QComboBox:focus, QDateEdit:focus, QDoubleSpinBox:focus {
            border-color: #4CAF50;
        }
        QPushButton {
            background-color: #4CAF50;
            color: white;
            border: none;
            padding: 8px 16px;
            border-radius: 4px;
            font-weight: bold;
            min-width: 100px;
        }
        QPushButton:hover {
            background-color: #45a049;
        }
        QLabel {
            font-weight: bold;
        }
    )";
    setStyleSheet(style);


}

void CommandForm::loadClients()
{
    comboClient->clear();
    auto clients = commandManager.getAvailableClients();

    for (const auto &client : clients)
    {
        comboClient->addItem(
            QString("%1 %2").arg(client.nom, client.prenom),
            client.id);
    }
}

void CommandForm::setMode(Mode mode)
{
    currentMode = mode;

    if (mode == Add)
    {
        setWindowTitle("Ajouter une Commande");
        clearForm();
    }
    else
    {
        setWindowTitle("Modifier la Commande");
    }
}

void CommandForm::loadCommand(int commandId)
{
    currentCommand = commandManager.getCommand(commandId);
    fillForm(currentCommand);
}

void CommandForm::onSave()
{
    CommandData formData = getFormData();

    if (currentMode == Add)
    {
        if (commandManager.addCommand(formData))
        {
            // Send email notification for new command
            Client clientManager;

            // Get the newly created command ID
            QSqlQuery query;
            query.prepare("SELECT MAX(ID_COMMANDE) FROM COMMANDE");
            if (query.exec() && query.next())
            {
                formData.id = query.value(0).toInt();
            }

            ClientData client = clientManager.getClient(formData.clientId);

            if (!client.email.isEmpty())
            {
                qDebug() << "Client found, sending email via RapidAPI to:" << client.email;
                qDebug() << "Client name:" << client.nom << client.prenom;

                EmailService *emailService = new EmailService(this);
                emailService->sendCommandConfirmation(formData, client);

                // Clean up after a longer delay to ensure email sending completes
                QTimer::singleShot(10000, emailService, &EmailService::deleteLater);

                // Show immediate feedback
                QMessageBox::information(this, "Commande",
                                         "✅ Commande créée avec succès!\n📧 Un email de confirmation sera envoyé via RapidAPI à " + client.email);
            }
            else
            {
                qDebug() << "Client email is empty for client:" << client.nom << client.prenom;
                QMessageBox::information(this, "Commande",
                                         "✅ Commande créée avec succès!\n⚠️ Aucun email configuré pour ce client.");
            }

            accept();
        }
    }
    else
    {
        formData.id = currentCommand.id;
        if (commandManager.updateCommand(formData))
        {
            accept();
        }
    }
}

void CommandForm::onCancel()
{
    reject();
}

void CommandForm::clearForm()
{
    if (comboClient->count() > 0)
        comboClient->setCurrentIndex(0);
    dateEditCommande->setDate(QDate::currentDate());
    lineEditAdresseLivraison->clear();
    comboStatut->setCurrentIndex(0);
    spinBoxMontant->setValue(0.0);
}

void CommandForm::fillForm(const CommandData &command)
{
    // Find and select client
    for (int i = 0; i < comboClient->count(); ++i)
    {
        if (comboClient->itemData(i).toInt() == command.clientId)
        {
            comboClient->setCurrentIndex(i);
            break;
        }
    }

    dateEditCommande->setDate(command.dateCommande);
    lineEditAdresseLivraison->setText(command.adresseLivraison);

    // Find and select status
    int statusIndex = comboStatut->findText(command.statut);
    if (statusIndex >= 0)
    {
        comboStatut->setCurrentIndex(statusIndex);
    }

    spinBoxMontant->setValue(command.montant);
}

CommandData CommandForm::getFormData()
{
    CommandData command;
    command.clientId = comboClient->currentData().toInt();
    command.dateCommande = dateEditCommande->date();
    command.adresseLivraison = lineEditAdresseLivraison->text().trimmed();
    command.statut = comboStatut->currentText();
    command.montant = spinBoxMontant->value();
    return command;
}

void CommandForm::setInitialDate(const QDate &date)
{
    if (date.isValid())
    {
        dateEditCommande->setDate(date);
    }
}



bool CommandForm::validateForm()
{
    QString errorMsg;

    // Add telephone validation if field exists


    // ...existing validation code...

    if (!errorMsg.isEmpty())
    {
        QMessageBox::warning(this, "Validation", errorMsg);
        return false;
    }

    return true;
}
