#ifndef DATABASEMANAGER_H
#define DATABASEMANAGER_H

#include "models.h"

#include <QSqlDatabase>
#include <QString>
#include <QStringList>

// DatabaseManager 负责 SQLite 连接、建表、演示数据初始化和所有持久化读写。
class DatabaseManager
{
public:
    DatabaseManager();
    ~DatabaseManager();

    bool initialize();
    QString lastError() const;

    QStringList fetchCategories() const;
    QStringList fetchDifficulties() const;
    QList<Question> fetchQuestions(const QString &category = QString(),
                                   const QString &difficulty = QString()) const;
    QList<Question> fetchWrongQuestions() const;

    bool savePracticeRecord(int questionId,
                            const QString &userAnswer,
                            bool isCorrect,
                            int elapsedSeconds);
    QList<PracticeRecord> fetchRecentPracticeRecords(int limit = 30) const;
    StudySummary fetchStudySummary() const;

    bool saveDiagnosisRecord(const QString &language,
                             const QString &code,
                             const QString &issue,
                             const QString &result);
    QList<DiagnosisRecord> fetchRecentDiagnosisRecords(int limit = 30) const;

private:
    bool createTables();
    bool seedDemoQuestionsIfNeeded();
    bool insertQuestion(const Question &question);
    QString databasePath() const;
    Question readQuestion(QSqlQuery &query) const;

    mutable QString m_lastError;
    QString m_connectionName;
    QSqlDatabase m_database;
};

#endif // DATABASEMANAGER_H
