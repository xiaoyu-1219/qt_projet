#ifndef QUESTIONSERVICE_H
#define QUESTIONSERVICE_H

#include "databasemanager.h"

// QuestionService 封装题库查询，MainWindow 不直接拼数据库条件。
class QuestionService
{
public:
    explicit QuestionService(DatabaseManager *database);

    QStringList categories() const;
    QStringList difficulties() const;
    QList<Question> questions(const QString &category, const QString &difficulty) const;

private:
    DatabaseManager *m_database = nullptr;
};

#endif // QUESTIONSERVICE_H
