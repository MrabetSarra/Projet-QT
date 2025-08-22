#include "command.h"
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QSqlError>
#include <QDebug>
#include <QMessageBox>

Command::Command()
{
}

bool Command::addCommand(const CommandData &command)
{
    QString errorMsg;
    if (!validateCommandData(command, errorMsg))
    {
        QMessageBox::warning(nullptr, "Validation", errorMsg);
        return false;
    }

    QSqlQuery query;
    query.prepare("INSERT INTO COMMANDE (ID_COMMANDE, ID_CLIENT, DATE_COMMANDE, "
                  "ADRESSE_LIVRAISON, STATUT, MONTANT) "
                  "VALUES (SEQ_COMMANDE.NEXTVAL, :clientId, :dateCommande, "
                  ":adresseLivraison, :statut, :montant)");

    query.bindValue(":clientId", command.clientId);
    query.bindValue(":dateCommande", command.dateCommande);
    query.bindValue(":adresseLivraison", command.adresseLivraison);
    query.bindValue(":statut", command.statut);
    query.bindValue(":montant", command.montant);

    if (!query.exec())
    {
        qDebug() << "Error adding command:" << query.lastError().text();
        QMessageBox::critical(nullptr, "Erreur Base de Données",
                              "Erreur lors de l'ajout de la commande: " + query.lastError().text());
        return false;
    }

    return true;
}

bool Command::updateCommand(const CommandData &command)
{
    QString errorMsg;
    if (!validateCommandData(command, errorMsg))
    {
        QMessageBox::warning(nullptr, "Validation", errorMsg);
        return false;
    }

    QSqlQuery query;
    query.prepare("UPDATE COMMANDE SET ID_CLIENT = :clientId, DATE_COMMANDE = :dateCommande, "
                  "ADRESSE_LIVRAISON = :adresseLivraison, STATUT = :statut, MONTANT = :montant "
                  "WHERE ID_COMMANDE = :id");

    query.bindValue(":clientId", command.clientId);
    query.bindValue(":dateCommande", command.dateCommande);
    query.bindValue(":adresseLivraison", command.adresseLivraison);
    query.bindValue(":statut", command.statut);
    query.bindValue(":montant", command.montant);
    query.bindValue(":id", command.id);

    if (!query.exec())
    {
        qDebug() << "Error updating command:" << query.lastError().text();
        QMessageBox::critical(nullptr, "Erreur Base de Données",
                              "Erreur lors de la modification de la commande: " + query.lastError().text());
        return false;
    }

    return true;
}

bool Command::deleteCommand(int id)
{
    QSqlQuery query;
    query.prepare("DELETE FROM COMMANDE WHERE ID_COMMANDE = :id");
    query.bindValue(":id", id);

    if (!query.exec())
    {
        qDebug() << "Error deleting command:" << query.lastError().text();
        QMessageBox::critical(nullptr, "Erreur Base de Données",
                              "Erreur lors de la suppression de la commande: " + query.lastError().text());
        return false;
    }

    return true;
}

CommandData Command::getCommand(int id)
{
    CommandData command;
    QSqlQuery query;
    query.prepare("SELECT c.ID_COMMANDE, c.ID_CLIENT, cl.NOM || ' ' || cl.PRENOM as CLIENT_NAME, "
                  "c.DATE_COMMANDE, c.ADRESSE_LIVRAISON, c.STATUT, c.MONTANT "
                  "FROM COMMANDE c JOIN CLIENT cl ON c.ID_CLIENT = cl.ID_CLIENT "
                  "WHERE c.ID_COMMANDE = :id");
    query.bindValue(":id", id);

    if (query.exec() && query.next())
    {
        command.id = query.value(0).toInt();
        command.clientId = query.value(1).toInt();
        command.clientName = query.value(2).toString();
        command.dateCommande = query.value(3).toDate();
        command.adresseLivraison = query.value(4).toString();
        command.statut = query.value(5).toString();
        command.montant = query.value(6).toDouble();
    }
    else
    {
        qDebug() << "Error getting command:" << query.lastError().text();
    }

    return command;
}

QList<CommandData> Command::getCommands(const QDate &startDate, const QDate &endDate, const QString &status)
{
    QList<CommandData> commands;
    QString sql = "SELECT c.ID_COMMANDE, c.ID_CLIENT, cl.NOM || ' ' || cl.PRENOM as CLIENT_NAME, "
                  "c.DATE_COMMANDE, c.ADRESSE_LIVRAISON, c.STATUT, c.MONTANT "
                  "FROM COMMANDE c JOIN CLIENT cl ON c.ID_CLIENT = cl.ID_CLIENT";

    QString whereClause = buildFilterClause(startDate, endDate, status);
    if (!whereClause.isEmpty())
    {
        sql += " WHERE " + whereClause;
    }

    sql += " ORDER BY c.DATE_COMMANDE DESC";

    QSqlQuery query;
    query.prepare(sql);

    // Bind parameters if needed
    if (startDate.isValid())
    {
        query.bindValue(":startDate", startDate);
    }
    if (endDate.isValid())
    {
        query.bindValue(":endDate", endDate);
    }
    if (!status.isEmpty())
    {
        query.bindValue(":status", status);
    }

    qDebug() << "Executing query:" << sql;
    qDebug() << "Start date:" << startDate << "End date:" << endDate << "Status:" << status;

    if (query.exec())
    {
        while (query.next())
        {
            CommandData command;
            command.id = query.value(0).toInt();
            command.clientId = query.value(1).toInt();
            command.clientName = query.value(2).toString();
            command.dateCommande = query.value(3).toDate();
            command.adresseLivraison = query.value(4).toString();
            command.statut = query.value(5).toString();
            command.montant = query.value(6).toDouble();
            commands.append(command);
        }
        qDebug() << "Found" << commands.size() << "commands";
    }
    else
    {
        qDebug() << "Error getting commands:" << query.lastError().text();
    }

    return commands;
}

QString Command::buildFilterClause(const QDate &startDate, const QDate &endDate, const QString &status)
{
    QStringList conditions;

    if (startDate.isValid())
    {
        conditions << "c.DATE_COMMANDE >= :startDate";
    }

    if (endDate.isValid())
    {
        conditions << "c.DATE_COMMANDE <= :endDate";
    }

    if (!status.isEmpty())
    {
        conditions << "c.STATUT = :status";
    }

    return conditions.join(" AND ");
}

bool Command::validateCommandData(const CommandData &command, QString &errorMessage)
{
    if (command.clientId <= 0)
    {
        errorMessage = "Veuillez sélectionner un client.";
        return false;
    }

    if (!command.dateCommande.isValid())
    {
        errorMessage = "La date de commande est invalide.";
        return false;
    }

    if (command.adresseLivraison.trimmed().isEmpty())
    {
        errorMessage = "L'adresse de livraison est obligatoire.";
        return false;
    }

    if (command.statut.trimmed().isEmpty())
    {
        errorMessage = "Le statut est obligatoire.";
        return false;
    }

    if (command.montant < 0)
    {
        errorMessage = "Le montant ne peut pas être négatif.";
        return false;
    }

    return true;
}

QList<ClientData> Command::getAvailableClients()
{
    Client clientManager;
    return clientManager.getClients();
}

QStringList Command::getStatusList()
{
    return {"En attente", "En cours", "Livré", "Annulé"};
}

double Command::getTotalAmount(int clientId)
{
    QSqlQuery query;
    QString sql = "SELECT SUM(MONTANT) FROM COMMANDE";

    if (clientId > 0)
    {
        sql += " WHERE ID_CLIENT = :clientId";
        query.prepare(sql);
        query.bindValue(":clientId", clientId);
    }
    else
    {
        query.prepare(sql);
    }

    if (query.exec() && query.next())
    {
        return query.value(0).toDouble();
    }

    return 0.0;
}

int Command::getCommandCountByStatus(const QString &status)
{
    QSqlQuery query;
    query.prepare("SELECT COUNT(*) FROM COMMANDE WHERE STATUT = :status");
    query.bindValue(":status", status);

    if (query.exec() && query.next())
    {
        return query.value(0).toInt();
    }

    return 0;
}
