#include "aiclient.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QTimer>

AiClient::AiClient(QObject *parent)
    : QObject(parent)
    , m_endpoint(QStringLiteral("https://api.openai.com/v1/chat/completions"))
    , m_model(QStringLiteral("gpt-4.1-mini"))
{
}

void AiClient::configure(const QString &apiKey, const QString &endpoint, const QString &model)
{
    m_apiKey = apiKey.trimmed();
    m_endpoint = endpoint.trimmed().isEmpty()
                     ? QStringLiteral("https://api.openai.com/v1/chat/completions")
                     : endpoint.trimmed();
    m_model = model.trimmed().isEmpty() ? QStringLiteral("gpt-4.1-mini") : model.trimmed();
}

bool AiClient::isDemoMode() const
{
    return m_apiKey.isEmpty();
}

void AiClient::sendRequest(const AiRequest &request,
                           const std::function<void(const AiResponse &)> &callback)
{
    if (isDemoMode()) {
        const AiResponse response = buildDemoResponse(request);
        QTimer::singleShot(450, this, [callback, response]() {
            if (callback) {
                callback(response);
            }
        });
        return;
    }

    // 使用 OpenAI 兼容的 Chat Completions 请求格式，后续可替换为其他兼容网关。
    QNetworkRequest networkRequest{QUrl(m_endpoint)};
    networkRequest.setHeader(QNetworkRequest::ContentTypeHeader, QStringLiteral("application/json"));
    networkRequest.setRawHeader("Authorization", QStringLiteral("Bearer %1").arg(m_apiKey).toUtf8());

    QJsonArray messages;
    messages.append(QJsonObject{
        {QStringLiteral("role"), QStringLiteral("system")},
        {QStringLiteral("content"), QStringLiteral("你是一个中文编程学习与代码诊断助手，回答要结构化、准确、适合面试复习。")}
    });
    messages.append(QJsonObject{
        {QStringLiteral("role"), QStringLiteral("user")},
        {QStringLiteral("content"), request.prompt}
    });

    const QJsonObject payload{
        {QStringLiteral("model"), m_model},
        {QStringLiteral("messages"), messages},
        {QStringLiteral("temperature"), 0.3}
    };

    QNetworkReply *reply = m_networkManager.post(networkRequest, QJsonDocument(payload).toJson());
    connect(reply, &QNetworkReply::finished, this, [this, reply, callback]() {
        AiResponse response;
        const QByteArray data = reply->readAll();

        if (reply->error() != QNetworkReply::NoError) {
            response.success = false;
            response.errorMessage = QStringLiteral("AI 请求失败：%1").arg(reply->errorString());
        } else {
            response = parseNetworkResponse(data);
        }

        reply->deleteLater();
        if (callback) {
            callback(response);
        }
    });
}

AiResponse AiClient::buildDemoResponse(const AiRequest &request) const
{
    Q_UNUSED(request)

    AiResponse response;
    response.success = true;

    if (request.scene == QStringLiteral("diagnose_code")) {
        response.content = QStringLiteral(
            "【演示模式】未配置 API Key，以下为本地模拟诊断结果。\n\n"
            "1. 问题定位\n"
            "   先检查循环边界、空指针、数组越界和返回值遗漏，这些是面试代码中最常见的问题。\n\n"
            "2. 可能原因\n"
            "   当前代码可能没有覆盖空输入、单元素输入或边界下标，导致特殊用例失败。\n\n"
            "3. 修改建议\n"
            "   在函数开头补充边界判断；循环条件统一使用左闭右开或左闭右闭，不要混用；关键变量命名要表达含义。\n\n"
            "4. 优化方向\n"
            "   如果存在重复查找，可以考虑哈希表、双指针或二分等结构化方法降低复杂度。\n\n"
            "5. 复杂度或稳定性分析\n"
            "   修改后需要补充空输入、重复元素、极大值和目标不存在等测试用例。");
    } else if (request.scene == QStringLiteral("learning_plan")) {
        response.content = QStringLiteral(
            "【演示模式】学习建议：\n\n"
            "1. 当前状态\n"
            "   先根据正确率最低的分类进行复习，避免只刷熟悉题型。\n\n"
            "2. 未来 3 天安排\n"
            "   第 1 天复盘错题并整理模板；第 2 天做同类变体题；第 3 天限时模拟并总结表达。\n\n"
            "3. 推荐题型\n"
            "   优先练习算法基础、C++ 内存管理、操作系统线程与网络连接建立过程。\n\n"
            "4. 学习误区\n"
            "   不要只背答案，要能说清楚边界条件、复杂度和替代方案。");
    } else {
        response.content = QStringLiteral(
            "【演示模式】AI 讲解：\n\n"
            "1. 解题思路\n"
            "   先识别题目的数据结构和约束，再选择复杂度合适的方法。面试中要主动说明为什么不用暴力解法。\n\n"
            "2. 用户答案点评\n"
            "   如果答案包含核心思路，可以继续补充边界条件、复杂度和关键步骤；如果只写结论，需要补充推导过程。\n\n"
            "3. 关键知识点\n"
            "   关注状态维护、边界处理、异常输入和时间/空间复杂度。\n\n"
            "4. 易错点\n"
            "   常见错误是下标越界、空输入未处理、循环条件不一致以及没有说明复杂度。\n\n"
            "5. 可继续练习的方向\n"
            "   做 2 到 3 道同类变体题，并尝试用口述方式讲清楚完整解法。");
    }

    return response;
}

AiResponse AiClient::parseNetworkResponse(const QByteArray &data) const
{
    AiResponse response;
    const QJsonDocument document = QJsonDocument::fromJson(data);
    if (!document.isObject()) {
        response.success = false;
        response.errorMessage = QStringLiteral("AI 返回内容不是有效 JSON。");
        return response;
    }

    const QJsonObject root = document.object();
    if (root.contains(QStringLiteral("error"))) {
        const QJsonObject error = root.value(QStringLiteral("error")).toObject();
        response.success = false;
        response.errorMessage = error.value(QStringLiteral("message")).toString(QStringLiteral("AI 服务返回错误。"));
        return response;
    }

    const QJsonArray choices = root.value(QStringLiteral("choices")).toArray();
    if (choices.isEmpty()) {
        response.success = false;
        response.errorMessage = QStringLiteral("AI 返回中没有 choices 字段。");
        return response;
    }

    const QJsonObject message = choices.first().toObject().value(QStringLiteral("message")).toObject();
    response.content = message.value(QStringLiteral("content")).toString().trimmed();
    response.success = !response.content.isEmpty();
    if (!response.success) {
        response.errorMessage = QStringLiteral("AI 返回内容为空。");
    }
    return response;
}
