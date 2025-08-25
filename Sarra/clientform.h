#ifndef CLIENTFORM_H
#define CLIENTFORM_H

#include <QDialog>
#include <QFormLayout>
#include <QLineEdit>
#include <QPushButton>
#include <QLabel>
#include "client.h"

class ClientForm : public QDialog
{
    Q_OBJECT

public:
    enum Mode
    {
        Add,
        Edit
    };

    explicit ClientForm(QWidget *parent = nullptr);

    void setMode(Mode mode);
    void loadClient(int clientId);

private slots:
    void onSave();
    void onCancel();
    void validatePhoneInput(const QString &text);
    void onAccepted(); // Override accept method

private:
    Mode currentMode;
    ClientData currentClient;
    Client clientManager;

    // UI components
    QFormLayout *formLayout;
    QLineEdit *lineEditNom;
    QLineEdit *lineEditPrenom;
    QLineEdit *lineEditAdresse;
    QLineEdit *lineEditTelephone;
    QLineEdit *lineEditEmail;
    QPushButton *btnSave;
    QPushButton *btnCancel;

    void setupUI();
    void clearForm();
    void fillForm(const ClientData &client);
    ClientData getFormData();
    bool validateForm();
    void setupPhoneValidation();
    void setFieldError(QLineEdit *field, bool hasError);
};

#endif // CLIENTFORM_H
