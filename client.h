#ifndef CLIENT_H
#define CLIENT_H

#include <QString>
#include <QList>
#include <QSqlQuery>
#include <QSqlError>
#include <QDebug>

struct ClientData
{
    int id;
    QString nom;
    QString prenom;
    QString adresse;
    QString telephone;
    QString email;

    ClientData() : id(0) {}
};

class Client
{
public:
    Client();

    // CRUD operations
    bool addClient(const ClientData &client);
    bool updateClient(const ClientData &client);
    bool deleteClient(int id);
    ClientData getClient(int id);
    QList<ClientData> getClients(const QString &searchText = "", int sortOption = 0);

    // Import/Export
    bool exportToExcel(const QString &filePath);

    // Validation
    bool validateClientData(const ClientData &client, QString &errorMessage);

    // Getters/Setters for current client
    void setCurrentClient(const ClientData &client) { currentClient = client; }
    ClientData getCurrentClient() const { return currentClient; }

    // Statistics
    int getClientCommandCount(int clientId);

private:
    ClientData currentClient;

    // Helper methods
    QString getSortClause(int sortOption);
    QList<ClientData> parseExcelFile(const QString &filePath);
    bool writeExcelFile(const QString &filePath, const QList<ClientData> &clients);
};

#endif // CLIENT_H
