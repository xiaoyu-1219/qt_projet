#include "mainwindow.h"
#include "ui_mainwindow.h"

#include "aiclient.h"
#include "databasemanager.h"
#include "diagnosisservice.h"
#include "practiceservice.h"
#include "questionservice.h"

#include <QApplication>
#include <QCheckBox>
#include <QComboBox>
#include <QFormLayout>
#include <QFrame>
#include <QGridLayout>
#include <QGroupBox>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMessageBox>
#include <QPushButton>
#include <QScrollArea>
#include <QSettings>
#include <QSplitter>
#include <QStackedWidget>
#include <QStatusBar>
#include <QTableWidget>
#include <QTextBrowser>
#include <QTextEdit>
#include <QVBoxLayout>

namespace {

QString formatDateTime(const QDateTime &dateTime)
{
    return dateTime.isValid() ? dateTime.toString(QStringLiteral("yyyy-MM-dd HH:mm")) : QStringLiteral("-");
}

QString compactText(QString text, int maxLength = 80)
{
    text.replace(QLatin1Char('\n'), QLatin1Char(' '));
    text = text.simplified();
    if (text.size() > maxLength) {
        return text.left(maxLength) + QStringLiteral("...");
    }
    return text;
}

QLabel *createTitleLabel(const QString &text, int pointSize = 18)
{
    auto *label = new QLabel(text);
    QFont font = label->font();
    font.setPointSize(pointSize);
    font.setBold(true);
    label->setFont(font);
    return label;
}

QLabel *createStatValueLabel()
{
    auto *label = new QLabel(QStringLiteral("0"));
    QFont font = label->font();
    font.setPointSize(20);
    font.setBold(true);
    label->setFont(font);
    label->setAlignment(Qt::AlignCenter);
    return label;
}

QFrame *createStatCard(const QString &title, QLabel *valueLabel)
{
    auto *frame = new QFrame;
    frame->setObjectName(QStringLiteral("statCard"));
    frame->setFrameShape(QFrame::StyledPanel);

    auto *layout = new QVBoxLayout(frame);
    auto *titleLabel = new QLabel(title);
    titleLabel->setAlignment(Qt::AlignCenter);
    layout->addWidget(titleLabel);
    layout->addWidget(valueLabel);
    return frame;
}

QString questionHtml(const Question &question)
{
    return QStringLiteral(
               "<h3>%1</h3>"
               "<p><b>分类：</b>%2　<b>难度：</b>%3　<b>语言：</b>%4</p>"
               "<p><b>标签：</b>%5</p>"
               "<p style='line-height:1.5'>%6</p>")
        .arg(question.title.toHtmlEscaped(),
             question.category.toHtmlEscaped(),
             question.difficulty.toHtmlEscaped(),
             question.language.toHtmlEscaped(),
             question.tags.toHtmlEscaped(),
             question.content.toHtmlEscaped());
}

} // namespace

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);
    initializeServices();
    buildInterface();
    loadApiSettings();
    applyApiSettings();
    loadQuestionFilters();
    loadQuestions();
    refreshDashboard();
    refreshHistory();
}

MainWindow::~MainWindow()
{
    delete m_diagnosisService;
    delete m_practiceService;
    delete m_questionService;
    delete m_aiClient;
    delete m_database;
    delete ui;
}

void MainWindow::initializeServices()
{
    m_database = new DatabaseManager;
    if (!m_database->initialize()) {
        QMessageBox::critical(this,
                              QStringLiteral("数据库初始化失败"),
                              m_database->lastError());
    }

    m_aiClient = new AiClient(this);
    m_questionService = new QuestionService(m_database);
    m_practiceService = new PracticeService(m_database);
    m_diagnosisService = new DiagnosisService(m_database, m_aiClient);
}

void MainWindow::buildInterface()
{
    setWindowTitle(QStringLiteral("AI 编程学习与代码诊断智能体"));
    resize(1180, 760);

    auto *central = new QWidget(this);
    auto *rootLayout = new QHBoxLayout(central);
    rootLayout->setContentsMargins(0, 0, 0, 0);
    rootLayout->setSpacing(0);

    m_navigationList = new QListWidget;
    m_navigationList->setFixedWidth(210);
    m_navigationList->addItems({QStringLiteral("学习概览"),
                                QStringLiteral("面试刷题"),
                                QStringLiteral("AI 代码诊断"),
                                QStringLiteral("历史记录")});
    m_navigationList->setCurrentRow(0);

    m_pages = new QStackedWidget;
    rootLayout->addWidget(m_navigationList);
    rootLayout->addWidget(m_pages, 1);
    setCentralWidget(central);

    setupHomePage();
    setupQuestionPage();
    setupDiagnosisPage();
    setupHistoryPage();
    setupConnections();

    setStyleSheet(QStringLiteral(R"STYLE(
        QMainWindow { background: #f5f7fb; }
        QListWidget {
            background: #18202f;
            color: #dfe7f3;
            border: none;
            font-size: 15px;
            padding: 12px 0;
        }
        QListWidget::item {
            min-height: 42px;
            padding-left: 18px;
        }
        QListWidget::item:selected {
            background: #2f80ed;
            color: white;
        }
        QFrame#panel, QFrame#statCard {
            background: white;
            border: 1px solid #dce3ee;
            border-radius: 8px;
        }
        QLabel#panelTitle {
            font-weight: 700;
            font-size: 16px;
        }
        QPushButton {
            min-height: 30px;
            padding: 4px 14px;
        }
        QTextEdit, QTextBrowser, QLineEdit, QComboBox, QTableWidget {
            background: white;
            border: 1px solid #cfd8e3;
            border-radius: 5px;
            padding: 4px;
        }
    )STYLE"));
}

QFrame *MainWindow::createPanel(const QString &title, QVBoxLayout **bodyLayout)
{
    auto *frame = new QFrame;
    frame->setObjectName(QStringLiteral("panel"));
    frame->setFrameShape(QFrame::StyledPanel);

    auto *layout = new QVBoxLayout(frame);
    layout->setContentsMargins(16, 14, 16, 16);
    layout->setSpacing(10);

    auto *titleLabel = new QLabel(title);
    titleLabel->setObjectName(QStringLiteral("panelTitle"));
    layout->addWidget(titleLabel);

    if (bodyLayout) {
        *bodyLayout = layout;
    }
    return frame;
}

void MainWindow::setupHomePage()
{
    auto *scrollArea = new QScrollArea;
    scrollArea->setWidgetResizable(true);
    auto *page = new QWidget;
    auto *layout = new QVBoxLayout(page);
    layout->setContentsMargins(24, 20, 24, 24);
    layout->setSpacing(16);

    layout->addWidget(createTitleLabel(QStringLiteral("AI 编程学习与代码诊断助手")));
    auto *subTitle = new QLabel(QStringLiteral("本地题库 + SQLite 学习记录 + 云端/演示模式 AI 分析，适合作为课程设计或毕业设计主流程。"));
    subTitle->setWordWrap(true);
    layout->addWidget(subTitle);

    m_totalPracticeLabel = createStatValueLabel();
    m_accuracyLabel = createStatValueLabel();
    m_diagnosisCountLabel = createStatValueLabel();
    m_weakCategoryLabel = createStatValueLabel();

    auto *statGrid = new QGridLayout;
    statGrid->setSpacing(12);
    statGrid->addWidget(createStatCard(QStringLiteral("练习次数"), m_totalPracticeLabel), 0, 0);
    statGrid->addWidget(createStatCard(QStringLiteral("正确率"), m_accuracyLabel), 0, 1);
    statGrid->addWidget(createStatCard(QStringLiteral("诊断次数"), m_diagnosisCountLabel), 0, 2);
    statGrid->addWidget(createStatCard(QStringLiteral("薄弱分类"), m_weakCategoryLabel), 0, 3);
    layout->addLayout(statGrid);

    QVBoxLayout *apiBody = nullptr;
    auto *apiPanel = createPanel(QStringLiteral("AI API 设置"), &apiBody);
    auto *form = new QFormLayout;
    m_endpointEdit = new QLineEdit;
    m_modelEdit = new QLineEdit;
    m_apiKeyEdit = new QLineEdit;
    m_apiKeyEdit->setEchoMode(QLineEdit::Password);
    form->addRow(QStringLiteral("接口地址"), m_endpointEdit);
    form->addRow(QStringLiteral("模型名称"), m_modelEdit);
    form->addRow(QStringLiteral("API Key"), m_apiKeyEdit);
    apiBody->addLayout(form);

    auto *saveButton = new QPushButton(QStringLiteral("保存并应用设置"));
    apiBody->addWidget(saveButton, 0, Qt::AlignLeft);
    connect(saveButton, &QPushButton::clicked, this, [this]() {
        saveApiSettings();
        applyApiSettings();
        showStatusMessage(m_aiClient->isDemoMode()
                              ? QStringLiteral("未填写 API Key，当前使用演示模式。")
                              : QStringLiteral("AI API 设置已应用。"));
    });
    layout->addWidget(apiPanel);

    QVBoxLayout *planBody = nullptr;
    auto *planPanel = createPanel(QStringLiteral("AI 学习建议"), &planBody);
    m_learningPlanBrowser = new QTextBrowser;
    m_learningPlanBrowser->setMinimumHeight(180);
    m_learningPlanBrowser->setPlainText(QStringLiteral("点击生成学习建议后，会根据练习记录、正确率和薄弱分类生成复习计划。"));
    m_learningPlanButton = new QPushButton(QStringLiteral("生成学习建议"));
    planBody->addWidget(m_learningPlanBrowser);
    planBody->addWidget(m_learningPlanButton, 0, Qt::AlignLeft);
    layout->addWidget(planPanel);

    layout->addStretch();
    scrollArea->setWidget(page);
    m_pages->addWidget(scrollArea);
}

void MainWindow::setupQuestionPage()
{
    auto *page = new QWidget;
    auto *layout = new QVBoxLayout(page);
    layout->setContentsMargins(24, 20, 24, 24);
    layout->setSpacing(12);

    layout->addWidget(createTitleLabel(QStringLiteral("面试刷题")));

    auto *filterLayout = new QHBoxLayout;
    m_categoryCombo = new QComboBox;
    m_difficultyCombo = new QComboBox;
    auto *reloadButton = new QPushButton(QStringLiteral("刷新题目"));
    filterLayout->addWidget(new QLabel(QStringLiteral("分类")));
    filterLayout->addWidget(m_categoryCombo);
    filterLayout->addWidget(new QLabel(QStringLiteral("难度")));
    filterLayout->addWidget(m_difficultyCombo);
    filterLayout->addWidget(reloadButton);
    filterLayout->addStretch();
    layout->addLayout(filterLayout);

    auto *splitter = new QSplitter(Qt::Horizontal);
    m_questionList = new QListWidget;
    splitter->addWidget(m_questionList);

    auto *rightWidget = new QWidget;
    auto *rightLayout = new QVBoxLayout(rightWidget);
    rightLayout->setContentsMargins(0, 0, 0, 0);
    rightLayout->setSpacing(10);

    m_questionTitleLabel = createTitleLabel(QStringLiteral("请选择一道题"), 16);
    m_questionMetaLabel = new QLabel(QStringLiteral("分类 / 难度 / 语言"));
    m_questionContentBrowser = new QTextBrowser;
    m_questionContentBrowser->setMinimumHeight(135);

    m_userAnswerEdit = new QTextEdit;
    m_userAnswerEdit->setPlaceholderText(QStringLiteral("在这里写下你的思路、关键步骤或代码片段。"));
    m_userAnswerEdit->setMinimumHeight(120);
    m_markCorrectCheck = new QCheckBox(QStringLiteral("本题已掌握 / 本次答对"));

    auto *buttonLayout = new QHBoxLayout;
    m_submitAnswerButton = new QPushButton(QStringLiteral("保存练习记录"));
    m_showAnswerButton = new QPushButton(QStringLiteral("查看参考答案"));
    m_explainButton = new QPushButton(QStringLiteral("AI 讲解"));
    buttonLayout->addWidget(m_submitAnswerButton);
    buttonLayout->addWidget(m_showAnswerButton);
    buttonLayout->addWidget(m_explainButton);
    buttonLayout->addStretch();

    m_referenceAnswerBrowser = new QTextBrowser;
    m_referenceAnswerBrowser->setMinimumHeight(100);
    m_referenceAnswerBrowser->setVisible(false);
    m_aiExplainBrowser = new QTextBrowser;
    m_aiExplainBrowser->setMinimumHeight(150);
    m_aiExplainBrowser->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOn);
    m_aiExplainBrowser->setPlainText(QStringLiteral("AI 讲解结果会显示在这里。"));

    rightLayout->addWidget(m_questionTitleLabel);
    rightLayout->addWidget(m_questionMetaLabel);
    rightLayout->addWidget(m_questionContentBrowser);
    rightLayout->addWidget(new QLabel(QStringLiteral("我的答案")));
    rightLayout->addWidget(m_userAnswerEdit);
    rightLayout->addWidget(m_markCorrectCheck);
    rightLayout->addLayout(buttonLayout);
    rightLayout->addWidget(new QLabel(QStringLiteral("参考答案")));
    rightLayout->addWidget(m_referenceAnswerBrowser);
    rightLayout->addWidget(new QLabel(QStringLiteral("AI 讲解")));
    rightLayout->addWidget(m_aiExplainBrowser);

    // 题目内容、答案和 AI 讲解都可能很长，放入滚动区后窗口较小时也能上下滑动查看。
    auto *rightScrollArea = new QScrollArea;
    rightScrollArea->setWidgetResizable(true);
    rightScrollArea->setFrameShape(QFrame::NoFrame);
    rightScrollArea->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    rightScrollArea->setWidget(rightWidget);

    splitter->addWidget(rightScrollArea);
    splitter->setStretchFactor(0, 1);
    splitter->setStretchFactor(1, 3);
    layout->addWidget(splitter, 1);

    connect(reloadButton, &QPushButton::clicked, this, &MainWindow::loadQuestions);

    m_pages->addWidget(page);
}

void MainWindow::setupDiagnosisPage()
{
    auto *page = new QWidget;
    auto *layout = new QVBoxLayout(page);
    layout->setContentsMargins(24, 20, 24, 24);
    layout->setSpacing(12);

    layout->addWidget(createTitleLabel(QStringLiteral("AI 代码诊断")));

    auto *topLayout = new QHBoxLayout;
    m_languageCombo = new QComboBox;
    m_languageCombo->addItems({QStringLiteral("C++"),
                               QStringLiteral("Python"),
                               QStringLiteral("Java"),
                               QStringLiteral("SQL"),
                               QStringLiteral("通用")});
    auto *sampleButton = new QPushButton(QStringLiteral("填入示例代码"));
    m_diagnoseButton = new QPushButton(QStringLiteral("开始诊断"));
    topLayout->addWidget(new QLabel(QStringLiteral("语言")));
    topLayout->addWidget(m_languageCombo);
    topLayout->addWidget(sampleButton);
    topLayout->addWidget(m_diagnoseButton);
    topLayout->addStretch();
    layout->addLayout(topLayout);

    auto *splitter = new QSplitter(Qt::Horizontal);
    auto *inputWidget = new QWidget;
    auto *inputLayout = new QVBoxLayout(inputWidget);
    inputLayout->setContentsMargins(0, 0, 0, 0);
    m_codeEdit = new QTextEdit;
    m_codeEdit->setPlaceholderText(QStringLiteral("粘贴需要诊断的代码。"));
    m_issueEdit = new QTextEdit;
    m_issueEdit->setPlaceholderText(QStringLiteral("可选：填写报错信息、题目要求或你怀疑的问题。"));
    m_issueEdit->setMaximumHeight(120);
    inputLayout->addWidget(new QLabel(QStringLiteral("代码")));
    inputLayout->addWidget(m_codeEdit, 1);
    inputLayout->addWidget(new QLabel(QStringLiteral("问题描述")));
    inputLayout->addWidget(m_issueEdit);

    m_diagnosisResultBrowser = new QTextBrowser;
    m_diagnosisResultBrowser->setPlainText(QStringLiteral("诊断结果会显示在这里。"));

    splitter->addWidget(inputWidget);
    splitter->addWidget(m_diagnosisResultBrowser);
    splitter->setStretchFactor(0, 2);
    splitter->setStretchFactor(1, 2);
    layout->addWidget(splitter, 1);

    connect(sampleButton, &QPushButton::clicked, this, &MainWindow::fillSampleCode);
    m_pages->addWidget(page);
}

void MainWindow::setupHistoryPage()
{
    auto *page = new QWidget;
    auto *layout = new QVBoxLayout(page);
    layout->setContentsMargins(24, 20, 24, 24);
    layout->setSpacing(12);

    auto *topLayout = new QHBoxLayout;
    topLayout->addWidget(createTitleLabel(QStringLiteral("历史记录与错题本")));
    auto *refreshButton = new QPushButton(QStringLiteral("刷新"));
    topLayout->addStretch();
    topLayout->addWidget(refreshButton);
    layout->addLayout(topLayout);

    auto *splitter = new QSplitter(Qt::Vertical);

    m_practiceTable = new QTableWidget;
    m_practiceTable->setColumnCount(5);
    m_practiceTable->setHorizontalHeaderLabels({QStringLiteral("时间"),
                                                QStringLiteral("题目"),
                                                QStringLiteral("分类"),
                                                QStringLiteral("结果"),
                                                QStringLiteral("回答摘要")});
    m_practiceTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    m_practiceTable->setEditTriggers(QAbstractItemView::NoEditTriggers);

    m_diagnosisTable = new QTableWidget;
    m_diagnosisTable->setColumnCount(5);
    m_diagnosisTable->setHorizontalHeaderLabels({QStringLiteral("时间"),
                                                 QStringLiteral("语言"),
                                                 QStringLiteral("问题"),
                                                 QStringLiteral("代码摘要"),
                                                 QStringLiteral("诊断摘要")});
    m_diagnosisTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    m_diagnosisTable->setEditTriggers(QAbstractItemView::NoEditTriggers);

    m_wrongQuestionBrowser = new QTextBrowser;

    auto *practiceBox = new QGroupBox(QStringLiteral("最近练习"));
    auto *practiceLayout = new QVBoxLayout(practiceBox);
    practiceLayout->addWidget(m_practiceTable);

    auto *diagnosisBox = new QGroupBox(QStringLiteral("最近诊断"));
    auto *diagnosisLayout = new QVBoxLayout(diagnosisBox);
    diagnosisLayout->addWidget(m_diagnosisTable);

    auto *wrongBox = new QGroupBox(QStringLiteral("错题本"));
    auto *wrongLayout = new QVBoxLayout(wrongBox);
    wrongLayout->addWidget(m_wrongQuestionBrowser);

    splitter->addWidget(practiceBox);
    splitter->addWidget(diagnosisBox);
    splitter->addWidget(wrongBox);
    layout->addWidget(splitter, 1);

    connect(refreshButton, &QPushButton::clicked, this, [this]() {
        refreshDashboard();
        refreshHistory();
    });

    m_pages->addWidget(page);
}

void MainWindow::setupConnections()
{
    connect(m_navigationList, &QListWidget::currentRowChanged, m_pages, &QStackedWidget::setCurrentIndex);
    connect(m_navigationList, &QListWidget::currentRowChanged, this, [this](int row) {
        if (row == 0) {
            refreshDashboard();
        } else if (row == 3) {
            refreshHistory();
        }
    });

    connect(m_categoryCombo, &QComboBox::currentTextChanged, this, &MainWindow::loadQuestions);
    connect(m_difficultyCombo, &QComboBox::currentTextChanged, this, &MainWindow::loadQuestions);
    connect(m_questionList, &QListWidget::currentRowChanged, this, &MainWindow::showQuestion);
    connect(m_submitAnswerButton, &QPushButton::clicked, this, &MainWindow::submitCurrentAnswer);
    connect(m_showAnswerButton, &QPushButton::clicked, this, [this]() {
        if (!m_currentQuestion.isValid()) {
            return;
        }
        m_referenceAnswerBrowser->setVisible(true);
        m_referenceAnswerBrowser->setPlainText(m_currentQuestion.answer);
    });
    connect(m_explainButton, &QPushButton::clicked, this, &MainWindow::requestQuestionExplanation);
    connect(m_diagnoseButton, &QPushButton::clicked, this, &MainWindow::runCodeDiagnosis);
    connect(m_learningPlanButton, &QPushButton::clicked, this, &MainWindow::requestLearningPlan);
}

void MainWindow::loadApiSettings()
{
    QSettings settings(QStringLiteral("QT_AI"), QStringLiteral("LearningAssistant"));
    m_endpointEdit->setText(settings.value(QStringLiteral("ai/endpoint"),
                                           QStringLiteral("https://api.openai.com/v1/chat/completions"))
                                .toString());
    m_modelEdit->setText(settings.value(QStringLiteral("ai/model"), QStringLiteral("gpt-4.1-mini")).toString());
    m_apiKeyEdit->setText(settings.value(QStringLiteral("ai/apiKey")).toString());
}

void MainWindow::saveApiSettings()
{
    QSettings settings(QStringLiteral("QT_AI"), QStringLiteral("LearningAssistant"));
    settings.setValue(QStringLiteral("ai/endpoint"), m_endpointEdit->text().trimmed());
    settings.setValue(QStringLiteral("ai/model"), m_modelEdit->text().trimmed());
    // 课程演示项目将 Key 保存在本机 QSettings；正式产品应改为系统凭据管理或服务端代理。
    settings.setValue(QStringLiteral("ai/apiKey"), m_apiKeyEdit->text().trimmed());
}

void MainWindow::applyApiSettings()
{
    m_aiClient->configure(m_apiKeyEdit->text(), m_endpointEdit->text(), m_modelEdit->text());
}

void MainWindow::loadQuestionFilters()
{
    m_categoryCombo->blockSignals(true);
    m_difficultyCombo->blockSignals(true);

    m_categoryCombo->clear();
    m_categoryCombo->addItems(m_questionService->categories());
    m_difficultyCombo->clear();
    m_difficultyCombo->addItems(m_questionService->difficulties());

    m_categoryCombo->blockSignals(false);
    m_difficultyCombo->blockSignals(false);
}

void MainWindow::loadQuestions()
{
    if (!m_questionService || !m_questionList) {
        return;
    }

    m_currentQuestions = m_questionService->questions(m_categoryCombo->currentText(),
                                                      m_difficultyCombo->currentText());
    m_questionList->clear();
    for (const Question &question : std::as_const(m_currentQuestions)) {
        auto *item = new QListWidgetItem(QStringLiteral("%1\n%2 · %3")
                                             .arg(question.title, question.category, question.difficulty));
        item->setData(Qt::UserRole, question.id);
        m_questionList->addItem(item);
    }

    if (!m_currentQuestions.isEmpty()) {
        m_questionList->setCurrentRow(0);
    } else {
        m_currentQuestion = Question();
        m_questionTitleLabel->setText(QStringLiteral("没有匹配题目"));
        m_questionMetaLabel->clear();
        m_questionContentBrowser->setPlainText(QStringLiteral("请调整分类或难度筛选条件。"));
    }
}

void MainWindow::showQuestion(int row)
{
    if (row < 0 || row >= m_currentQuestions.size()) {
        return;
    }

    m_currentQuestion = m_currentQuestions.at(row);
    m_questionStartedAt = QDateTime::currentDateTime();
    m_questionTitleLabel->setText(m_currentQuestion.title);
    m_questionMetaLabel->setText(QStringLiteral("%1 / %2 / %3")
                                     .arg(m_currentQuestion.category,
                                          m_currentQuestion.difficulty,
                                          m_currentQuestion.language));
    m_questionContentBrowser->setHtml(questionHtml(m_currentQuestion));
    m_userAnswerEdit->clear();
    m_markCorrectCheck->setChecked(false);
    m_referenceAnswerBrowser->clear();
    m_referenceAnswerBrowser->setVisible(false);
    m_aiExplainBrowser->setPlainText(QStringLiteral("AI 讲解结果会显示在这里。"));
}

void MainWindow::submitCurrentAnswer()
{
    if (!m_currentQuestion.isValid()) {
        QMessageBox::information(this, QStringLiteral("提示"), QStringLiteral("请先选择一道题。"));
        return;
    }

    const QString answer = m_userAnswerEdit->toPlainText().trimmed();
    if (answer.isEmpty()) {
        QMessageBox::information(this, QStringLiteral("提示"), QStringLiteral("请先填写你的答案或思路。"));
        return;
    }

    const int elapsedSeconds = m_questionStartedAt.isValid()
                                   ? m_questionStartedAt.secsTo(QDateTime::currentDateTime())
                                   : 0;
    const bool ok = m_practiceService->saveAnswer(m_currentQuestion,
                                                  answer,
                                                  m_markCorrectCheck->isChecked(),
                                                  elapsedSeconds);
    if (!ok) {
        QMessageBox::warning(this, QStringLiteral("保存失败"), m_database->lastError());
        return;
    }

    showStatusMessage(QStringLiteral("练习记录已保存。"));
    refreshDashboard();
    refreshHistory();
}

void MainWindow::requestQuestionExplanation()
{
    if (!m_currentQuestion.isValid()) {
        QMessageBox::information(this, QStringLiteral("提示"), QStringLiteral("请先选择一道题。"));
        return;
    }

    applyApiSettings();
    m_explainButton->setEnabled(false);
    m_aiExplainBrowser->setPlainText(QStringLiteral("AI 正在生成讲解，请稍候..."));

    m_diagnosisService->explainQuestion(m_currentQuestion,
                                        m_userAnswerEdit->toPlainText().trimmed(),
                                        [this](const AiResponse &response) {
                                            m_explainButton->setEnabled(true);
                                            if (response.success) {
                                                m_aiExplainBrowser->setPlainText(response.content);
                                            } else {
                                                m_aiExplainBrowser->setPlainText(response.errorMessage);
                                            }
                                        });
}

void MainWindow::runCodeDiagnosis()
{
    const QString code = m_codeEdit->toPlainText().trimmed();
    if (code.isEmpty()) {
        QMessageBox::information(this, QStringLiteral("提示"), QStringLiteral("请先粘贴需要诊断的代码。"));
        return;
    }

    applyApiSettings();
    m_diagnoseButton->setEnabled(false);
    m_diagnosisResultBrowser->setPlainText(QStringLiteral("AI 正在分析代码，请稍候..."));

    m_diagnosisService->diagnoseCode(m_languageCombo->currentText(),
                                     code,
                                     m_issueEdit->toPlainText().trimmed(),
                                     [this](const AiResponse &response) {
                                         m_diagnoseButton->setEnabled(true);
                                         if (response.success) {
                                             m_diagnosisResultBrowser->setPlainText(response.content);
                                             refreshDashboard();
                                             refreshHistory();
                                         } else {
                                             m_diagnosisResultBrowser->setPlainText(response.errorMessage);
                                         }
                                     });
}

void MainWindow::fillSampleCode()
{
    m_languageCombo->setCurrentText(QStringLiteral("C++"));
    m_codeEdit->setPlainText(QStringLiteral(R"CPP(
#include <vector>
using namespace std;

int binarySearch(vector<int>& nums, int target) {
    int left = 0;
    int right = nums.size();
    while (left <= right) {
        int mid = (left + right) / 2;
        if (nums[mid] == target) return mid;
        if (nums[mid] < target) {
            left = mid + 1;
        } else {
            right = mid - 1;
        }
    }
    return -1;
}
)CPP"));
    m_issueEdit->setPlainText(QStringLiteral("这段二分查找在某些输入下会越界或结果不稳定，请帮我定位问题。"));
}

void MainWindow::refreshDashboard()
{
    const StudySummary summary = m_practiceService->summary();
    m_totalPracticeLabel->setText(QString::number(summary.totalPractice));
    m_accuracyLabel->setText(QStringLiteral("%1%").arg(QString::number(summary.accuracy, 'f', 1)));
    m_diagnosisCountLabel->setText(QString::number(summary.totalDiagnosis));
    m_weakCategoryLabel->setText(summary.weakCategory);
}

void MainWindow::refreshHistory()
{
    const QList<PracticeRecord> practiceRecords = m_practiceService->recentRecords(30);
    m_practiceTable->setRowCount(practiceRecords.size());
    for (int row = 0; row < practiceRecords.size(); ++row) {
        const PracticeRecord &record = practiceRecords.at(row);
        m_practiceTable->setItem(row, 0, new QTableWidgetItem(formatDateTime(record.createdAt)));
        m_practiceTable->setItem(row, 1, new QTableWidgetItem(record.questionTitle));
        m_practiceTable->setItem(row, 2, new QTableWidgetItem(record.category));
        m_practiceTable->setItem(row, 3, new QTableWidgetItem(record.isCorrect ? QStringLiteral("掌握")
                                                                                : QStringLiteral("待复习")));
        m_practiceTable->setItem(row, 4, new QTableWidgetItem(compactText(record.userAnswer)));
    }

    const QList<DiagnosisRecord> diagnosisRecords = m_database->fetchRecentDiagnosisRecords(30);
    m_diagnosisTable->setRowCount(diagnosisRecords.size());
    for (int row = 0; row < diagnosisRecords.size(); ++row) {
        const DiagnosisRecord &record = diagnosisRecords.at(row);
        m_diagnosisTable->setItem(row, 0, new QTableWidgetItem(formatDateTime(record.createdAt)));
        m_diagnosisTable->setItem(row, 1, new QTableWidgetItem(record.language));
        m_diagnosisTable->setItem(row, 2, new QTableWidgetItem(compactText(record.issue, 60)));
        m_diagnosisTable->setItem(row, 3, new QTableWidgetItem(compactText(record.code, 80)));
        m_diagnosisTable->setItem(row, 4, new QTableWidgetItem(compactText(record.result, 90)));
    }

    const QList<Question> wrongQuestions = m_practiceService->wrongQuestions();
    if (wrongQuestions.isEmpty()) {
        m_wrongQuestionBrowser->setPlainText(QStringLiteral("暂无错题。保存练习记录时未勾选“本题已掌握”会进入这里。"));
        return;
    }

    QString html;
    for (const Question &question : wrongQuestions) {
        html += QStringLiteral("<h3>%1</h3><p><b>%2 / %3</b>　%4</p><p>%5</p><hr/>")
                    .arg(question.title.toHtmlEscaped(),
                         question.category.toHtmlEscaped(),
                         question.difficulty.toHtmlEscaped(),
                         question.tags.toHtmlEscaped(),
                         question.content.toHtmlEscaped());
    }
    m_wrongQuestionBrowser->setHtml(html);
}

void MainWindow::requestLearningPlan()
{
    applyApiSettings();
    m_learningPlanButton->setEnabled(false);
    m_learningPlanBrowser->setPlainText(QStringLiteral("AI 正在生成学习建议，请稍候..."));

    m_diagnosisService->buildLearningPlan(m_practiceService->summary(),
                                          [this](const AiResponse &response) {
                                              m_learningPlanButton->setEnabled(true);
                                              if (response.success) {
                                                  m_learningPlanBrowser->setPlainText(response.content);
                                              } else {
                                                  m_learningPlanBrowser->setPlainText(response.errorMessage);
                                              }
                                          });
}

void MainWindow::showStatusMessage(const QString &message, int timeoutMs)
{
    statusBar()->showMessage(message, timeoutMs);
}
