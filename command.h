#ifndef COMMAND_H
#define COMMAND_H

#include <QString>
#include <QDate>
#include <QList>
#include <QSqlQuery>
#include "client.h"

struct CommandData
{
    int id;
    int clientId;
    QString clientName;
    QDate dateCommande;
    QString adresseLivraison;
    QString statut;
    double montant;

    CommandData() : id(0), clientId(0), montant(0.0) {}
};

class Command
{
public:
    Command();

    // CRUD operations
    bool addCommand(const CommandData &command);
    bool updateCommand(const CommandData &command);
    bool deleteCommand(int id);
    CommandData getCommand(int id);
    QList<CommandData> getCommands(const QDate &startDate = QDate(),
                                   const QDate &endDate = QDate(),
                                   const QString &status = "");

    // Validation
    bool validateCommandData(const CommandData &command, QString &errorMessage);

    // Getters/Setters
    void setCurrentCommand(const CommandData &command) { currentCommand = command; }
    CommandData getCurrentCommand() const { return currentCommand; }

    // Helper methods
    QList<ClientData> getAvailableClients();
    QStringList getStatusList();

    // Statistics
    double getTotalAmount(int clientId = 0);
    int getCommandCountByStatus(const QString &status);

private:
    CommandData currentCommand;

    // Helper methods
    QString buildFilterClause(const QDate &startDate, const QDate &endDate, const QString &status);
};

#endif // COMMAND_H
