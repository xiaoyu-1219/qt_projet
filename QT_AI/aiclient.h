#ifndef AICLIENT_H
#define AICLIENT_H

#include <QNetworkAccessManager>
#include <QObject>
#include <QString>

#include <functional>

struct AiRequest
{
    QString scene;
    QString prompt;
};

struct AiResponse
{
    bool success = false;
    QString content;
    QString errorMessage;
};

// AiClient 统一封装云端模型调用；API Key 为空时自动进入演示模式。
class AiClient : public QObject
{
    Q_OBJECT

public:
    explicit AiClient(QObject *parent = nullptr);

    void configure(const QString &apiKey, const QString &endpoint, const QString &model);
    bool isDemoMode() const;

    void sendRequest(const AiRequest &request, const std::function<void(const AiResponse &)> &callback);

private:
    AiResponse buildDemoResponse(const AiRequest &request) const;
    AiResponse parseNetworkResponse(const QByteArray &data) const;

    QString m_apiKey;
    QString m_endpoint;
    QString m_model;
    QNetworkAccessManager m_networkManager;
};

#endif // AICLIENT_H
