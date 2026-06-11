#ifndef PRACTICESERVICE_H
#define PRACTICESERVICE_H

#include "databasemanager.h"

// PracticeService 管理答题记录、错题和学习统计。
class PracticeService
{
public:
    explicit PracticeService(DatabaseManager *database);

    bool saveAnswer(const Question &question,
                    const QString &userAnswer,
                    bool isCorrect,
                    int elapsedSeconds);
    QList<PracticeRecord> recentRecords(int limit = 30) const;
    QList<Question> wrongQuestions() const;
    StudySummary summary() const;

private:
    DatabaseManager *m_database = nullptr;
};

#endif // PRACTICESERVICE_H
