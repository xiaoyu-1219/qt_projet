#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include "models.h"

#include <QDateTime>
#include <QMainWindow>

QT_BEGIN_NAMESPACE
namespace Ui {
class MainWindow;
}
QT_END_NAMESPACE

class AiClient;
class DatabaseManager;
class DiagnosisService;
class PracticeService;
class QuestionService;

class QCheckBox;
class QComboBox;
class QFrame;
class QLabel;
class QLineEdit;
class QListWidget;
class QListWidgetItem;
class QPushButton;
class QStackedWidget;
class QTableWidget;
class QTextBrowser;
class QTextEdit;
class QVBoxLayout;

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;

private:
    void initializeServices();
    void buildInterface();
    void setupHomePage();
    void setupQuestionPage();
    void setupDiagnosisPage();
    void setupHistoryPage();
    void setupConnections();
    void loadApiSettings();
    void saveApiSettings();
    void applyApiSettings();
    void loadQuestionFilters();
    void loadQuestions();
    void showQuestion(int row);
    void submitCurrentAnswer();
    void requestQuestionExplanation();
    void runCodeDiagnosis();
    void fillSampleCode();
    void refreshDashboard();
    void refreshHistory();
    void requestLearningPlan();
    void showStatusMessage(const QString &message, int timeoutMs = 3500);

    QFrame *createPanel(const QString &title, QVBoxLayout **bodyLayout);

    Ui::MainWindow *ui;

    DatabaseManager *m_database = nullptr;
    AiClient *m_aiClient = nullptr;
    QuestionService *m_questionService = nullptr;
    PracticeService *m_practiceService = nullptr;
    DiagnosisService *m_diagnosisService = nullptr;

    QListWidget *m_navigationList = nullptr;
    QStackedWidget *m_pages = nullptr;

    QLabel *m_totalPracticeLabel = nullptr;
    QLabel *m_accuracyLabel = nullptr;
    QLabel *m_diagnosisCountLabel = nullptr;
    QLabel *m_weakCategoryLabel = nullptr;
    QLineEdit *m_apiKeyEdit = nullptr;
    QLineEdit *m_endpointEdit = nullptr;
    QLineEdit *m_modelEdit = nullptr;
    QTextBrowser *m_learningPlanBrowser = nullptr;
    QPushButton *m_learningPlanButton = nullptr;

    QComboBox *m_categoryCombo = nullptr;
    QComboBox *m_difficultyCombo = nullptr;
    QListWidget *m_questionList = nullptr;
    QLabel *m_questionTitleLabel = nullptr;
    QLabel *m_questionMetaLabel = nullptr;
    QTextBrowser *m_questionContentBrowser = nullptr;
    QTextEdit *m_userAnswerEdit = nullptr;
    QCheckBox *m_markCorrectCheck = nullptr;
    QTextBrowser *m_referenceAnswerBrowser = nullptr;
    QTextBrowser *m_aiExplainBrowser = nullptr;
    QPushButton *m_submitAnswerButton = nullptr;
    QPushButton *m_showAnswerButton = nullptr;
    QPushButton *m_explainButton = nullptr;

    QComboBox *m_languageCombo = nullptr;
    QTextEdit *m_codeEdit = nullptr;
    QTextEdit *m_issueEdit = nullptr;
    QTextBrowser *m_diagnosisResultBrowser = nullptr;
    QPushButton *m_diagnoseButton = nullptr;

    QTableWidget *m_practiceTable = nullptr;
    QTableWidget *m_diagnosisTable = nullptr;
    QTextBrowser *m_wrongQuestionBrowser = nullptr;

    QList<Question> m_currentQuestions;
    Question m_currentQuestion;
    QDateTime m_questionStartedAt;
};
#endif // MAINWINDOW_H
