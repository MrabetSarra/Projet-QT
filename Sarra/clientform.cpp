#include "clientform.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QMessageBox>
#include <QRegularExpressionValidator>
#include <QFormLayout>
#include <QLineEdit>
#include <QPushButton>
#include <QDialogButtonBox>

ClientForm::ClientForm(QWidget *parent)
    : QDialog(parent), currentMode(Add)
{
    setupUI();
    setupPhoneValidation();
}



void ClientForm::setupUI()
{
    setModal(true);
    setFixedSize(400, 300);

    // Main layout
    QVBoxLayout *mainLayout = new QVBoxLayout(this);

    // Form layout
    formLayout = new QFormLayout();

    // Form fields
    lineEditNom = new QLineEdit();
    lineEditPrenom = new QLineEdit();
    lineEditAdresse = new QLineEdit();
    lineEditTelephone = new QLineEdit();
    lineEditEmail = new QLineEdit();

    formLayout->addRow("Nom *:", lineEditNom);
    formLayout->addRow("Prénom *:", lineEditPrenom);
    formLayout->addRow("Adresse:", lineEditAdresse);
    formLayout->addRow("Téléphone *:", lineEditTelephone);
    formLayout->addRow("Email:", lineEditEmail);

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
    connect(btnSave, &QPushButton::clicked, this, &ClientForm::onSave);
    connect(btnCancel, &QPushButton::clicked, this, &ClientForm::onCancel);

    // Styling
    QString style = R"(
        QDialog {
            background-color: #f5f5f5;
        }
        QLineEdit {
            padding: 8px;
            border: 1px solid #d0d0d0;
            border-radius: 4px;
            background-color: white;
        }
        QLineEdit:focus {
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

void ClientForm::setMode(Mode mode)
{
    currentMode = mode;

    if (mode == Add)
    {
        setWindowTitle("Ajouter un Client");
        clearForm();
    }
    else
    {
        setWindowTitle("Modifier le Client");
    }
}

void ClientForm::loadClient(int clientId)
{
    currentClient = clientManager.getClient(clientId);
    fillForm(currentClient);
}

void ClientForm::onSave()
{
    if (!validateForm())
    {
        return; // Don't save if validation fails
    }

    ClientData formData = getFormData();

    if (currentMode == Add)
    {
        if (clientManager.addClient(formData))
        {
            accept();
        }
    }
    else
    {
        formData.id = currentClient.id;
        if (clientManager.updateClient(formData))
        {
            accept();
        }
    }
}

void ClientForm::onCancel()
{
    reject();
}

void ClientForm::clearForm()
{
    lineEditNom->clear();
    lineEditPrenom->clear();
    lineEditAdresse->clear();
    lineEditTelephone->clear();
    lineEditEmail->clear();
    lineEditNom->setFocus();
}

void ClientForm::fillForm(const ClientData &client)
{
    lineEditNom->setText(client.nom);
    lineEditPrenom->setText(client.prenom);
    lineEditAdresse->setText(client.adresse);
    lineEditTelephone->setText(client.telephone);
    lineEditEmail->setText(client.email);
}

ClientData ClientForm::getFormData()
{
    ClientData client;
    client.nom = lineEditNom->text().trimmed();
    client.prenom = lineEditPrenom->text().trimmed();
    client.adresse = lineEditAdresse->text().trimmed();
    client.telephone = lineEditTelephone->text().trimmed();
    client.email = lineEditEmail->text().trimmed();
    return client;
}

void ClientForm::setupPhoneValidation()
{
    // Add validation for telephone field
    QRegularExpressionValidator *phoneValidator = new QRegularExpressionValidator(QRegularExpression("\\d{0,8}"), this);
    lineEditTelephone->setValidator(phoneValidator);
    lineEditTelephone->setMaxLength(8);
    lineEditTelephone->setPlaceholderText("8 chiffres requis");

    // Connect signal to validate phone input in real-time
    connect(lineEditTelephone, &QLineEdit::textChanged, this, &ClientForm::validatePhoneInput);
}

void ClientForm::validatePhoneInput(const QString &text)
{
    // Remove any non-digit characters
    QString digitsOnly = text;
    digitsOnly.remove(QRegularExpression("[^0-9]"));

    // Limit to 8 digits
    if (digitsOnly.length() > 8)
    {
        digitsOnly = digitsOnly.left(8);
    }

    // Update the field if text was modified
    if (digitsOnly != text)
    {
        lineEditTelephone->setText(digitsOnly);
    }
}

void ClientForm::onAccepted()
{
    if (validateForm())
    {
        QDialog::accept();
    }
}

void ClientForm::setFieldError(QLineEdit *field, bool hasError)
{
    if (hasError)
    {
        field->setStyleSheet("QLineEdit { border: 2px solid #e74c3c; background-color: #fdf2f2; }");
    }
    else
    {
        field->setStyleSheet(""); // Reset to default style
    }
}

bool ClientForm::validateForm()
{
    QString errorMsg;
    QLineEdit *errorField = nullptr;

    // Reset all field styles
    setFieldError(lineEditNom, false);
    setFieldError(lineEditPrenom, false);
    setFieldError(lineEditTelephone, false);
    setFieldError(lineEditEmail, false);

    // Validate required fields
    if (lineEditNom->text().trimmed().isEmpty())
    {
        errorMsg = "Le nom est obligatoire.";
        errorField = lineEditNom;
    }
    else if (lineEditPrenom->text().trimmed().isEmpty())
    {
        errorMsg = "Le prénom est obligatoire.";
        errorField = lineEditPrenom;
    }
    else if (lineEditTelephone->text().trimmed().isEmpty())
    {
        errorMsg = "Le téléphone est obligatoire.";
        errorField = lineEditTelephone;
    }
    else if (lineEditTelephone->text().length() != 8)
    {
        errorMsg = "Le téléphone doit contenir exactement 8 chiffres.";
        errorField = lineEditTelephone;
    }
    else if (!lineEditTelephone->text().contains(QRegularExpression("^\\d{8}$")))
    {
        errorMsg = "Le téléphone ne doit contenir que des chiffres.";
        errorField = lineEditTelephone;
    }

    // Validate email if provided
    if (errorMsg.isEmpty() && !lineEditEmail->text().trimmed().isEmpty())
    {
        QRegularExpression emailRegex("^[\\w\\.-]+@[\\w\\.-]+\\.[a-zA-Z]{2,}$");
        if (!emailRegex.match(lineEditEmail->text()).hasMatch())
        {
            errorMsg = "Format d'email invalide.";
            errorField = lineEditEmail;
        }
    }

    // Show error message and highlight field if validation fails
    if (!errorMsg.isEmpty())
    {
        if (errorField)
        {
            setFieldError(errorField, true);
            errorField->setFocus();
        }
        QMessageBox::warning(this, "Erreur de validation", errorMsg);
        return false;
    }

    return true;
}
