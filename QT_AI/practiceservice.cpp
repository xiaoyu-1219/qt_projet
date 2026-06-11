#include "practiceservice.h"

PracticeService::PracticeService(DatabaseManager *database)
    : m_database(database)
{
}

bool PracticeService::saveAnswer(const Question &question,
                                 const QString &userAnswer,
                                 bool isCorrect,
                                 int elapsedSeconds)
{
    if (!question.isValid()) {
        return false;
    }

    return m_database->savePracticeRecord(question.id, userAnswer, isCorrect, elapsedSeconds);
}

QList<PracticeRecord> PracticeService::recentRecords(int limit) const
{
    return m_database->fetchRecentPracticeRecords(limit);
}

QList<Question> PracticeService::wrongQuestions() const
{
    return m_database->fetchWrongQuestions();
}

StudySummary PracticeService::summary() const
{
    return m_database->fetchStudySummary();
}
