#include "client.h"
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QSqlError>
#include <QDebug>
#include <QFileInfo>
#include <QMessageBox>
#include <QRegularExpression>
#include <QTextStream>
#include <QFile>

Client::Client()
{
}

bool Client::addClient(const ClientData &client)
{
    QString errorMsg;
    if (!validateClientData(client, errorMsg))
    {
        QMessageBox::warning(nullptr, "Validation", errorMsg);
        return false;
    }

    QSqlQuery query;
    query.prepare("INSERT INTO CLIENT (ID_CLIENT, NOM, PRENOM, ADRESSE, TELEPHONE, EMAIL) "
                  "VALUES (SEQ_CLIENT.NEXTVAL, :nom, :prenom, :adresse, :telephone, :email)");

    query.bindValue(":nom", client.nom);
    query.bindValue(":prenom", client.prenom);
    query.bindValue(":adresse", client.adresse);
    query.bindValue(":telephone", client.telephone);
    query.bindValue(":email", client.email);

    if (!query.exec())
    {
        qDebug() << "Error adding client:" << query.lastError().text();
        QMessageBox::critical(nullptr, "Erreur Base de Données",
                              "Erreur lors de l'ajout du client: " + query.lastError().text());
        return false;
    }

    return true;
}

bool Client::updateClient(const ClientData &client)
{
    QString errorMsg;
    if (!validateClientData(client, errorMsg))
    {
        QMessageBox::warning(nullptr, "Validation", errorMsg);
        return false;
    }

    QSqlQuery query;
    query.prepare("UPDATE CLIENT SET NOM = :nom, PRENOM = :prenom, "
                  "ADRESSE = :adresse, TELEPHONE = :telephone, EMAIL = :email "
                  "WHERE ID_CLIENT = :id");

    query.bindValue(":nom", client.nom);
    query.bindValue(":prenom", client.prenom);
    query.bindValue(":adresse", client.adresse);
    query.bindValue(":telephone", client.telephone);
    query.bindValue(":email", client.email);
    query.bindValue(":id", client.id);

    if (!query.exec())
    {
        qDebug() << "Error updating client:" << query.lastError().text();
        QMessageBox::critical(nullptr, "Erreur Base de Données",
                              "Erreur lors de la modification du client: " + query.lastError().text());
        return false;
    }

    return true;
}

bool Client::deleteClient(int id)
{
    // Check if client has commands
    QSqlQuery checkQuery;
    checkQuery.prepare("SELECT COUNT(*) FROM COMMANDE WHERE ID_CLIENT = :id");
    checkQuery.bindValue(":id", id);

    if (checkQuery.exec() && checkQuery.next())
    {
        int commandCount = checkQuery.value(0).toInt();
        if (commandCount > 0)
        {
            QMessageBox::warning(nullptr, "Suppression impossible",
                                 "Ce client a des commandes associées. Suppression impossible.");
            return false;
        }
    }

    QSqlQuery query;
    query.prepare("DELETE FROM CLIENT WHERE ID_CLIENT = :id");
    query.bindValue(":id", id);

    if (!query.exec())
    {
        qDebug() << "Error deleting client:" << query.lastError().text();
        QMessageBox::critical(nullptr, "Erreur Base de Données",
                              "Erreur lors de la suppression du client: " + query.lastError().text());
        return false;
    }

    return true;
}

ClientData Client::getClient(int id)
{
    ClientData client;
    QSqlQuery query;
    query.prepare("SELECT ID_CLIENT, NOM, PRENOM, ADRESSE, TELEPHONE, EMAIL FROM CLIENT WHERE ID_CLIENT = :id");
    query.bindValue(":id", id);

    if (query.exec() && query.next())
    {
        client.id = query.value(0).toInt();
        client.nom = query.value(1).toString();
        client.prenom = query.value(2).toString();
        client.adresse = query.value(3).toString();
        client.telephone = query.value(4).toString();
        client.email = query.value(5).toString();
    }

    return client;
}

QList<ClientData> Client::getClients(const QString &searchText, int sortOption)
{
    QList<ClientData> clients;
    QString sql = "SELECT ID_CLIENT, NOM, PRENOM, ADRESSE, TELEPHONE, EMAIL FROM CLIENT";

    if (!searchText.isEmpty())
    {
        sql += " WHERE UPPER(NOM) LIKE :search OR UPPER(PRENOM) LIKE :search "
               "OR UPPER(ADRESSE) LIKE :search OR TELEPHONE LIKE :search";
    }

    sql += getSortClause(sortOption);

    QSqlQuery query;
    query.prepare(sql);

    if (!searchText.isEmpty())
    {
        query.bindValue(":search", "%" + searchText.toUpper() + "%");
    }

    if (query.exec())
    {
        while (query.next())
        {
            ClientData client;
            client.id = query.value(0).toInt();
            client.nom = query.value(1).toString();
            client.prenom = query.value(2).toString();
            client.adresse = query.value(3).toString();
            client.telephone = query.value(4).toString();
            client.email = query.value(5).toString();
            clients.append(client);
        }
    }
    else
    {
        qDebug() << "Error getting clients:" << query.lastError().text();
    }

    return clients;
}

bool Client::validateClientData(const ClientData &client, QString &errorMessage)
{
    if (client.nom.trimmed().isEmpty())
    {
        errorMessage = "Le nom est obligatoire.";
        return false;
    }

    if (client.prenom.trimmed().isEmpty())
    {
        errorMessage = "Le prénom est obligatoire.";
        return false;
    }

    if (client.telephone.trimmed().isEmpty())
    {
        errorMessage = "Le téléphone est obligatoire.";
        return false;
    }

    // Validate telephone format - exactly 8 digits
    if (client.telephone.length() != 8)
    {
        errorMessage = "Le téléphone doit contenir exactement 8 chiffres.";
        return false;
    }

    QRegularExpression phoneRegex("^\\d{8}$");
    if (!phoneRegex.match(client.telephone).hasMatch())
    {
        errorMessage = "Le téléphone ne doit contenir que des chiffres (8 chiffres requis).";
        return false;
    }

    // Email validation
    if (!client.email.isEmpty())
    {
        QRegularExpression emailRegex("^[\\w\\.-]+@[\\w\\.-]+\\.[a-zA-Z]{2,}$");
        if (!emailRegex.match(client.email).hasMatch())
        {
            errorMessage = "Format d'email invalide.";
            return false;
        }
    }

    return true;
}

QString Client::getSortClause(int sortOption)
{
    switch (sortOption)
    {
    case 0:
        return " ORDER BY NOM, PRENOM";
    case 1:
        return " ORDER BY ADRESSE";
    case 2:
    {
        // Sort by number of commands
        return " ORDER BY (SELECT COUNT(*) FROM COMMANDE WHERE COMMANDE.ID_CLIENT = CLIENT.ID_CLIENT) DESC";
    }
    default:
        return " ORDER BY NOM";
    }
}

int Client::getClientCommandCount(int clientId)
{
    QSqlQuery query;
    query.prepare("SELECT COUNT(*) FROM COMMANDE WHERE ID_CLIENT = :id");
    query.bindValue(":id", clientId);

    if (query.exec() && query.next())
    {
        return query.value(0).toInt();
    }

    return 0;
}

bool Client::exportToExcel(const QString &filePath)
{
    // Determine the actual file format based on extension
    QString actualFilePath = filePath;
    bool isExcelFormat = filePath.endsWith(".xlsx", Qt::CaseInsensitive) ||
                         filePath.endsWith(".xls", Qt::CaseInsensitive);

    // If Excel format requested, change to CSV for compatibility
    if (isExcelFormat)
    {
        actualFilePath = filePath;
        actualFilePath.replace(QRegularExpression("\\.(xlsx|xls)$", QRegularExpression::CaseInsensitiveOption), ".csv");
    }

    QFile file(actualFilePath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text))
    {
        QMessageBox::warning(nullptr, "Erreur", "Impossible de créer le fichier: " + actualFilePath);
        return false;
    }

    QTextStream out(&file);

    // Set UTF-8 encoding for proper character handling
    out.setEncoding(QStringConverter::Utf8);

    // Write header with proper CSV format
    out << "ID,Nom,Prenom,Adresse,Telephone,Email,Nb Commandes\n";

    // Get all clients
    QList<ClientData> clients = getClients();

    for (const auto &client : clients)
    {
        int commandCount = getClientCommandCount(client.id);

        // Properly escape CSV fields that contain commas or quotes
        auto escapeCSV = [](const QString &field) -> QString
        {
            if (field.contains(",") || field.contains("\"") || field.contains("\n"))
            {
                QString escaped = field;
                escaped.replace("\"", "\"\"");
                return "\"" + escaped + "\"";
            }
            return field;
        };

        out << client.id << ","
            << escapeCSV(client.nom) << ","
            << escapeCSV(client.prenom) << ","
            << escapeCSV(client.adresse) << ","
            << escapeCSV(client.telephone) << ","
            << escapeCSV(client.email) << ","
            << commandCount << "\n";
    }

    file.close();

    QString message;
    if (isExcelFormat)
    {
        message = QString("Export réussi! %1 clients exportés vers:\n%2\n\nNote: Le fichier a été sauvé en format CSV pour compatibilité. "
                          "Vous pouvez l'ouvrir avec Excel en utilisant 'Données > Importer depuis CSV'.")
                      .arg(clients.size())
                      .arg(actualFilePath);
    }
    else
    {
        message = QString("Export réussi! %1 clients exportés vers:\n%2")
                      .arg(clients.size())
                      .arg(actualFilePath);
    }

    QMessageBox::information(nullptr, "Export terminé", message);
    return true;
}
