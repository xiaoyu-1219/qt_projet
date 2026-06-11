#include "diagnosisservice.h"

#include "promptbuilder.h"

DiagnosisService::DiagnosisService(DatabaseManager *database, AiClient *aiClient)
    : m_database(database)
    , m_aiClient(aiClient)
{
}

void DiagnosisService::explainQuestion(const Question &question,
                                       const QString &userAnswer,
                                       const std::function<void(const AiResponse &)> &callback)
{
    AiRequest request;
    request.scene = QStringLiteral("explain_question");
    request.prompt = PromptBuilder::buildQuestionExplanationPrompt(question, userAnswer);
    m_aiClient->sendRequest(request, callback);
}

void DiagnosisService::diagnoseCode(const QString &language,
                                    const QString &code,
                                    const QString &issue,
                                    const std::function<void(const AiResponse &)> &callback)
{
    AiRequest request;
    request.scene = QStringLiteral("diagnose_code");
    request.prompt = PromptBuilder::buildCodeDiagnosisPrompt(language, code, issue);

    m_aiClient->sendRequest(request, [this, language, code, issue, callback](const AiResponse &response) {
        if (response.success) {
            m_database->saveDiagnosisRecord(language, code, issue, response.content);
        }
        if (callback) {
            callback(response);
        }
    });
}

void DiagnosisService::buildLearningPlan(const StudySummary &summary,
                                         const std::function<void(const AiResponse &)> &callback)
{
    AiRequest request;
    request.scene = QStringLiteral("learning_plan");
    request.prompt = PromptBuilder::buildLearningPlanPrompt(summary);
    m_aiClient->sendRequest(request, callback);
}
