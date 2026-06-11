#include "promptbuilder.h"

QString PromptBuilder::buildQuestionExplanationPrompt(const Question &question,
                                                      const QString &userAnswer)
{
    // 固定输出结构，方便 QTextBrowser 展示，也方便答辩时说明“AI 讲解”的边界。
    return QStringLiteral(R"PROMPT(
你是一个严谨的编程面试学习助手。请基于下面题目和用户答案进行讲解。

题目标题：%1
分类：%2
难度：%3
语言：%4
题目内容：
%5

参考答案：
%6

用户答案：
%7

请按以下结构输出：
1. 解题思路
2. 用户答案点评
3. 关键知识点
4. 易错点
5. 可继续练习的方向
)PROMPT")
        .arg(question.title,
             question.category,
             question.difficulty,
             question.language,
             question.content,
             question.answer,
             userAnswer.isEmpty() ? QStringLiteral("用户暂未填写答案。") : userAnswer);
}

QString PromptBuilder::buildCodeDiagnosisPrompt(const QString &language,
                                                const QString &code,
                                                const QString &issue)
{
    // 不要求 AI 执行代码，只做静态分析，降低本地执行不可信代码的风险。
    return QStringLiteral(R"PROMPT(
你是一个 AI 代码诊断助手。请不要执行代码，只基于静态阅读进行分析。

语言：%1
用户描述的问题：
%2

代码：
```%1
%3
```

请按以下结构输出：
1. 问题定位
2. 可能原因
3. 修改建议
4. 优化方向
5. 复杂度或稳定性分析
)PROMPT")
        .arg(language,
             issue.isEmpty() ? QStringLiteral("用户未提供额外报错信息。") : issue,
             code);
}

QString PromptBuilder::buildLearningPlanPrompt(const StudySummary &summary)
{
    QString categoryText;
    for (auto it = summary.categoryPracticeCount.cbegin(); it != summary.categoryPracticeCount.cend(); ++it) {
        categoryText += QStringLiteral("- %1：%2 次\n").arg(it.key()).arg(it.value());
    }
    if (categoryText.isEmpty()) {
        categoryText = QStringLiteral("暂无分类练习记录。\n");
    }

    return QStringLiteral(R"PROMPT(
你是一个编程面试学习规划助手。请根据学习统计生成一份短期复习建议。

总练习次数：%1
正确次数：%2
正确率：%3%
代码诊断次数：%4
当前薄弱分类：%5
分类练习分布：
%6

请输出：
1. 当前学习状态判断
2. 未来 3 天复习安排
3. 推荐练习题型
4. 需要避免的学习误区
)PROMPT")
        .arg(summary.totalPractice)
        .arg(summary.correctPractice)
        .arg(QString::number(summary.accuracy, 'f', 1))
        .arg(summary.totalDiagnosis)
        .arg(summary.weakCategory)
        .arg(categoryText);
}
