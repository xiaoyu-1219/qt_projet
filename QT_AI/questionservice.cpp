#include "questionservice.h"

QuestionService::QuestionService(DatabaseManager *database)
    : m_database(database)
{
}

QStringList QuestionService::categories() const
{
    QStringList values = m_database->fetchCategories();
    values.prepend(QStringLiteral("全部"));
    return values;
}

QStringList QuestionService::difficulties() const
{
    QStringList values = m_database->fetchDifficulties();
    values.prepend(QStringLiteral("全部"));
    return values;
}

QList<Question> QuestionService::questions(const QString &category, const QString &difficulty) const
{
    return m_database->fetchQuestions(category, difficulty);
}
