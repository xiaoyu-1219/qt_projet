#ifndef DIAGNOSISSERVICE_H
#define DIAGNOSISSERVICE_H

#include "aiclient.h"
#include "databasemanager.h"

#include <functional>

// DiagnosisService 负责把业务场景转换为 AI 请求，并在成功后保存诊断历史。
class DiagnosisService
{
public:
    DiagnosisService(DatabaseManager *database, AiClient *aiClient);

    void explainQuestion(const Question &question,
                         const QString &userAnswer,
                         const std::function<void(const AiResponse &)> &callback);
    void diagnoseCode(const QString &language,
                      const QString &code,
                      const QString &issue,
                      const std::function<void(const AiResponse &)> &callback);
    void buildLearningPlan(const StudySummary &summary,
                           const std::function<void(const AiResponse &)> &callback);

private:
    DatabaseManager *m_database = nullptr;
    AiClient *m_aiClient = nullptr;
};

#endif // DIAGNOSISSERVICE_H
