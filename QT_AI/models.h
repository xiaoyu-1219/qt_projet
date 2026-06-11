#ifndef MODELS_H
#define MODELS_H

#include <QDateTime>
#include <QMap>
#include <QString>

// 题库中的一道面试/编程练习题。
struct Question
{
    int id = 0;
    QString title;
    QString category;
    QString difficulty;
    QString language;
    QString content;
    QString answer;
    QString tags;

    bool isValid() const { return id > 0; }
};

// 用户的一次刷题记录，用于统计正确率和生成错题本。
struct PracticeRecord
{
    int id = 0;
    int questionId = 0;
    QString questionTitle;
    QString category;
    QString userAnswer;
    bool isCorrect = false;
    int elapsedSeconds = 0;
    QDateTime createdAt;
};

// 一次代码诊断历史，保存用户代码、问题描述和 AI 返回结果。
struct DiagnosisRecord
{
    int id = 0;
    QString language;
    QString code;
    QString issue;
    QString result;
    QDateTime createdAt;
};

// 首页学习概览需要的聚合数据。
struct StudySummary
{
    int totalPractice = 0;
    int correctPractice = 0;
    int totalDiagnosis = 0;
    double accuracy = 0.0;
    QString weakCategory = QStringLiteral("暂无");
    QMap<QString, int> categoryPracticeCount;
};

#endif // MODELS_H
