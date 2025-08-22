#ifndef EMAILSERVICE_H
#define EMAILSERVICE_H

#include <QObject>
#include <QNetworkAccessManager>
#include <QNetworkRequest>
#include <QNetworkReply>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QTimer>
#include <QMessageBox>
#include <QDebug>
#include "command.h"
#include "client.h"

class EmailService : public QObject
{
    Q_OBJECT

public:
    explicit EmailService(QObject *parent = nullptr);

    void sendCommandConfirmation(const CommandData &command, const ClientData &client);

private slots:
    void onEmailSent(QNetworkReply *reply);

private:
    QNetworkAccessManager *networkManager;

    static const QString RAPIDAPI_KEY;
    static const QString RAPIDAPI_HOST;
    static const QString RAPIDAPI_URL;

    QString createEmailTemplate(const CommandData &command, const ClientData &client);
    QJsonObject createEmailPayload(const QString &toEmail, const QString &toName,
                                   const QString &subject, const QString &content);
};

#endif // EMAILSERVICE_H
