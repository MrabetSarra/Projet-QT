#ifndef COMMANDFORM_H
#define COMMANDFORM_H

#include <QDialog>
#include <QFormLayout>
#include <QLineEdit>
#include <QComboBox>
#include <QDateEdit>
#include <QDoubleSpinBox>
#include <QPushButton>
#include <QSqlQuery>
#include "command.h"

class CommandForm : public QDialog
{
    Q_OBJECT

public:
    enum Mode
    {
        Add,
        Edit
    };

    explicit CommandForm(QWidget *parent = nullptr);

    void setMode(Mode mode);
    void loadCommand(int commandId);
    void setInitialDate(const QDate &date); // Add this method

private slots:
    void onSave();
    void onCancel();

private:
    bool validateForm();
    Mode currentMode;
    CommandData currentCommand;
    Command commandManager;

    // UI components
    QFormLayout *formLayout;
    QComboBox *comboClient;
    QDateEdit *dateEditCommande;
    QLineEdit *lineEditAdresseLivraison;
    QComboBox *comboStatut;
    QDoubleSpinBox *spinBoxMontant;
    QPushButton *btnSave;
    QPushButton *btnCancel;

    void setupUI();
    void loadClients();
    void clearForm();
    void fillForm(const CommandData &command);
    CommandData getFormData();
};

#endif // COMMANDFORM_H
