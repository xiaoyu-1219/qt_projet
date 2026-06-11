#ifndef PROMPTBUILDER_H
#define PROMPTBUILDER_H

#include "models.h"

#include <QString>

// PromptBuilder 将业务数据转换成稳定的 AI 提示词，避免 UI 层拼接大段文本。
class PromptBuilder
{
public:
    static QString buildQuestionExplanationPrompt(const Question &question,
                                                  const QString &userAnswer);
    static QString buildCodeDiagnosisPrompt(const QString &language,
                                            const QString &code,
                                            const QString &issue);
    static QString buildLearningPlanPrompt(const StudySummary &summary);
};

#endif // PROMPTBUILDER_H
