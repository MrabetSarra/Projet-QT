#include "emailservice.h"
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QDebug>
#include <QMessageBox>
#include <QNetworkRequest>
#include <QSslConfiguration>

const QString EmailService::RAPIDAPI_KEY = "b5fc5a6067msh598b806df6a7ea8p14e423jsnbb4fbc9fde43";
const QString EmailService::RAPIDAPI_HOST = "send-bulk-emails.p.rapidapi.com";
const QString EmailService::RAPIDAPI_URL = "https://send-bulk-emails.p.rapidapi.com/api/send/otp/mail";

EmailService::EmailService(QObject *parent)
    : QObject(parent), networkManager(new QNetworkAccessManager(this))
{
    connect(networkManager, &QNetworkAccessManager::finished,
            this, &EmailService::onEmailSent);
}

void EmailService::sendCommandConfirmation(const CommandData &command, const ClientData &client)
{
    if (client.email.isEmpty())
    {
        qDebug() << "Client email is empty, skipping email notification";
        return;
    }

    qDebug() << "Preparing to send email via RapidAPI to:" << client.email;
    qDebug() << "Using RapidAPI Key:" << RAPIDAPI_KEY;
    qDebug() << "API URL:" << RAPIDAPI_URL;

    QString subject = QString("Confirmation de commande #%1 - LogiTrack").arg(command.id);
    QString content = createEmailTemplate(command, client);

    QJsonObject payload = createEmailPayload(client.email,
                                             client.nom + " " + client.prenom,
                                             subject, content);

    QNetworkRequest request;
    request.setUrl(QUrl(RAPIDAPI_URL));

    // Set RapidAPI headers
    request.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");
    request.setRawHeader("X-RapidAPI-Key", RAPIDAPI_KEY.toUtf8());
    request.setRawHeader("X-RapidAPI-Host", RAPIDAPI_HOST.toUtf8());
    request.setRawHeader("User-Agent", "LogiTrack/1.0");

    // Configure SSL
    QSslConfiguration sslConfig = QSslConfiguration::defaultConfiguration();
    sslConfig.setProtocol(QSsl::TlsV1_2OrLater);
    request.setSslConfiguration(sslConfig);

    QJsonDocument doc(payload);
    QByteArray jsonData = doc.toJson(QJsonDocument::Compact);

    qDebug() << "Sending email payload to RapidAPI:" << QString::fromUtf8(jsonData);

    QNetworkReply *reply = networkManager->post(request, jsonData);

    // Add timeout handling
    QTimer::singleShot(30000, reply, [reply]()
                       {
        if (reply->isRunning()) {
            qDebug() << "Email request timed out";
            reply->abort();
        } });
}

void EmailService::onEmailSent(QNetworkReply *reply)
{
    int statusCode = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
    QByteArray responseData = reply->readAll();

    qDebug() << "RapidAPI email response received.";
    qDebug() << "Status code:" << statusCode;
    qDebug() << "Response headers:";

    // Log all response headers for debugging
    const QList<QNetworkReply::RawHeaderPair> headers = reply->rawHeaderPairs();
    for (const auto &header : headers)
    {
        qDebug() << "  " << header.first << ":" << header.second;
    }

    qDebug() << "Response body:" << responseData;

    if (reply->error() == QNetworkReply::NoError && statusCode == 200)
    {
        qDebug() << "Email sent successfully via RapidAPI";

        QJsonDocument response = QJsonDocument::fromJson(responseData);
        QJsonObject responseObj = response.object();

        // Check for success indicators in RapidAPI response
        bool success = false;
        QString message = "Email envoyé avec succès";

        if (responseObj.contains("success"))
        {
            success = responseObj["success"].toBool();
        }
        else if (responseObj.contains("status"))
        {
            QString status = responseObj["status"].toString().toLower();
            success = (status == "success" || status == "sent" || status == "ok");
        }
        else if (statusCode == 200)
        {
            // Assume success if status code is 200 and no error indicators
            success = true;
        }

        if (responseObj.contains("message"))
        {
            message = responseObj["message"].toString();
        }

        if (success)
        {
            // Show success message in UI thread
            QTimer::singleShot(100, [this, message]()
                               {
                if (parent()) {
                    QMessageBox::information(qobject_cast<QWidget*>(parent()), 
                                           "Email", "✅ " + message);
                } });
        }
        else
        {
            qDebug() << "Email sending failed with message:" << message;
            QTimer::singleShot(100, [this, message]()
                               {
                if (parent()) {
                    QMessageBox::warning(qobject_cast<QWidget*>(parent()), 
                                        "Erreur Email", 
                                        "❌ Échec de l'envoi: " + message);
                } });
        }
    }
    else
    {
        QString errorMsg;
        if (statusCode == 401)
        {
            errorMsg = "Erreur d'authentification (401) - Vérifiez la clé RapidAPI";
        }
        else if (statusCode == 400)
        {
            errorMsg = "Requête invalide (400) - Vérifiez les données";
        }
        else if (statusCode == 403)
        {
            errorMsg = "Accès refusé (403) - Vérifiez les permissions RapidAPI";
        }
        else if (statusCode == 429)
        {
            errorMsg = "Limite de taux dépassée (429) - Trop de requêtes";
        }
        else
        {
            errorMsg = QString("Erreur HTTP %1: %2").arg(statusCode).arg(reply->errorString());
        }

        qDebug() << "Email sending failed:" << errorMsg;
        qDebug() << "Network error:" << reply->error();
        qDebug() << "Error response:" << responseData;

        // Try to parse error response
        QJsonDocument errorDoc = QJsonDocument::fromJson(responseData);
        if (!errorDoc.isNull())
        {
            QJsonObject errorObj = errorDoc.object();
            if (errorObj.contains("error"))
            {
                errorMsg += "\nDétails: " + errorObj["error"].toString();
            }
            else if (errorObj.contains("message"))
            {
                errorMsg += "\nDétails: " + errorObj["message"].toString();
            }
        }

        // Show error message in UI thread
        QTimer::singleShot(100, [this, errorMsg]()
                           {
            if (parent()) {
                QMessageBox::critical(qobject_cast<QWidget*>(parent()), 
                                    "Erreur Email", 
                                    "❌ " + errorMsg);
            } });
    }
    reply->deleteLater();
}

QJsonObject EmailService::createEmailPayload(const QString &toEmail, const QString &toName,
                                             const QString &subject, const QString &content)
{
    // Create payload according to RapidAPI Send Bulk Emails format
    QJsonObject payload;

    payload["subject"] = subject;
    payload["from"] = "jizel.ziadi@esprit.tn"; // Your verified sender email
    payload["to"] = toEmail;
    payload["senders_name"] = "LogiTrack";
    payload["body"] = content;

    return payload;
}

QString EmailService::createEmailTemplate(const CommandData &command, const ClientData &client)
{
    // Create a simpler HTML template optimized for the bulk email service
    QString html = QString(R"(
<!DOCTYPE html>
<html>
<head>
    <meta charset="UTF-8">
    <style>
        body { font-family: Arial, sans-serif; line-height: 1.6; color: #333; margin: 0; padding: 20px; }
        .container { max-width: 600px; margin: 0 auto; background: #ffffff; border: 1px solid #ddd; }
        .header { background: #2c3e50; color: white; padding: 20px; text-align: center; }
        .content { padding: 20px; }
        .details { background: #f8f9fa; padding: 15px; border-radius: 5px; margin: 15px 0; }
        .footer { background: #ecf0f1; padding: 15px; text-align: center; font-size: 12px; }
    </style>
</head>
<body>
    <div class="container">
        <div class="header">
            <h1>📦 LogiTrack</h1>
            <h2>Confirmation de Commande</h2>
        </div>
        
        <div class="content">
            <p>Bonjour <strong>%1 %2</strong>,</p>
            
            <p>Nous avons le plaisir de vous confirmer la réception de votre commande.</p>
            
            <div class="details">
                <h3>📋 Détails de votre commande</h3>
                <p><strong>Numéro:</strong> #%3</p>
                <p><strong>Date:</strong> %4</p>
                <p><strong>Adresse de livraison:</strong> %5</p>
                <p><strong>Statut:</strong> %6</p>
                <p><strong>Montant:</strong> %7 €</p>
            </div>
            
            <p>Votre commande est actuellement <strong>%6</strong>. Vous recevrez une mise à jour dès que le statut changera.</p>
            
            <p>Pour toute question, n'hésitez pas à nous contacter.</p>
            
            <p>Cordialement,<br><strong>L'équipe LogiTrack</strong></p>
        </div>
        
        <div class="footer">
            <p>© 2024 LogiTrack - Système de Gestion Logistique</p>
        </div>
    </div>
</body>
</html>
    )")
                       .arg(client.prenom)
                       .arg(client.nom)
                       .arg(command.id)
                       .arg(command.dateCommande.toString("dd/MM/yyyy"))
                       .arg(command.adresseLivraison)
                       .arg(command.statut)
                       .arg(QString::number(command.montant, 'f', 2));

    return html;
}
