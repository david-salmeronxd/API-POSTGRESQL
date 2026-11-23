#include <QApplication>
#include <QMainWindow>
#include <QWidget>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QPushButton>
#include <QLabel>
#include <QTableWidget>
#include <QHeaderView>
#include <QTimer>
#include <QProcess>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QMessageBox>
#include <QCloseEvent>
#include <QTextEdit>
#include <QTime>
#include <QDateTime>
#include <QUrl>
#include <QGroupBox>
#include <QScrollBar>
#include <QFrame>
#include <QProgressBar>
#include <QSpacerItem>
#include <QFontDatabase>
#include <QTabWidget>
#include <QSplitter>
#include <QTreeWidget>
#include <QLineEdit>
#include <QComboBox>
#include <QCheckBox>
#include <QFileDialog>
#include <QFile>
#include <QTextStream>
#include <QDir>
#include <QDateTime>

class ServiceCard : public QFrame {
    Q_OBJECT
public:
    explicit ServiceCard(const QString& name, const QString& displayName, QWidget* parent = nullptr)
        : QFrame(parent), serviceName(name) {
        setObjectName("ServiceCard");
        setFrameShape(QFrame::StyledPanel);
        setFixedHeight(120);
        setMinimumWidth(240);

        auto* layout = new QVBoxLayout(this);
        layout->setContentsMargins(16, 12, 16, 12);
        layout->setSpacing(8);

        auto* header = new QHBoxLayout();
        lblName = new QLabel(displayName);
        lblName->setObjectName("ServiceName");
        lblName->setFont(QFont("Segoe UI", 11, QFont::DemiBold));

        lblState = new QLabel("");
        lblState->setObjectName("ServiceState");
        lblState->setAlignment(Qt::AlignRight);
        lblState->setFont(QFont("Segoe UI", 16));

        header->addWidget(lblName);
        header->addStretch();
        header->addWidget(lblState);
        layout->addLayout(header);

        lblHealth = new QLabel("Health: unknown");
        lblHealth->setObjectName("ServiceHealth");
        lblHealth->setFont(QFont("Segoe UI", 9));
        layout->addWidget(lblHealth);

        progress = new QProgressBar();
        progress->setObjectName("ServiceProgress");
        progress->setRange(0, 0);
        progress->setTextVisible(false);
        progress->setFixedHeight(4);
        progress->hide();
        layout->addWidget(progress);

        layout->addStretch();
    }

    void updateStatus(const QString& state, const QString& health) {
        if (state == "running") {
            lblState->setText("[OK]");
            setProperty("state", "running");
        } else if (state == "exited") {
            lblState->setText("[DOWN]");
            setProperty("state", "exited");
        } else if (state == "created") {
            lblState->setText("[CREATED]");
            setProperty("state", "created");
        } else {
            lblState->setText("[STARTING]");
            setProperty("state", "starting");
        }

        QString healthText;
        if (health == "healthy") {
            healthText = "Health: healthy";
            lblHealth->setProperty("health", "healthy");
            progress->hide();
        } else if (health == "unhealthy") {
            healthText = "Health: unhealthy";
            lblHealth->setProperty("health", "unhealthy");
            progress->hide();
        } else if (health == "starting") {
            healthText = "Health: starting";
            lblHealth->setProperty("health", "starting");
            progress->show();
        } else {
            healthText = "Health: none";
            lblHealth->setProperty("health", "none");
            progress->hide();
        }
        lblHealth->setText(healthText);

        style()->unpolish(this);
        style()->polish(this);
        lblHealth->style()->unpolish(lblHealth);
        lblHealth->style()->polish(lblHealth);
    }

    QString getServiceName() const { return serviceName; }

private:
    QString serviceName;
    QLabel* lblName;
    QLabel* lblState;
    QLabel* lblHealth;
    QProgressBar* progress;
};

class ApiTestRunner : public QObject {
    Q_OBJECT
public:
    explicit ApiTestRunner(const QString& baseUrl, QObject* parent = nullptr)
        : QObject(parent), apiBaseUrl(baseUrl) {
        setupTests();
    }

    void runTests() {
        if (running) return;
        running = true;
        currentTest = 0;
        passed = 0;
        failed = 0;
        lastCreatedId = 0;
        testResults.clear();

        log("Starting test suite", "info");
        emit testsStarted();
        runNextTest();
    }

signals:
    void testLog(const QString& msg, const QString& level);
    void testsStarted();
    void testsFinished(int passed, int failed);
    void testProgress(int current, int total, const QString& name);

private slots:
    void runNextTest() {
        if (currentTest >= tests.size()) {
            running = false;
            log(QString("Tests completed: %1 passed, %2 failed").arg(passed).arg(failed),
                failed == 0 ? "success" : "error");
            emit testsFinished(passed, failed);
            return;
        }

        Test test = tests[currentTest];

        if (test.name == "Delete Producto" && lastCreatedId > 0) {
            test.path = QString("/api/productos/%1").arg(lastCreatedId);
        }

        emit testProgress(currentTest + 1, tests.size(), test.name);
        log(QString("Test %1/%2: %3").arg(currentTest + 1).arg(tests.size()).arg(test.name), "info");

        QNetworkRequest request{QUrl(apiBaseUrl + test.path)};
        request.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");

        QByteArray bodyData;
        if (!test.body.isEmpty()) {
            bodyData = QJsonDocument(test.body).toJson(QJsonDocument::Compact);
        }
        QNetworkReply* reply = netManager.sendCustomRequest(request, test.method.toUtf8(), bodyData);

        connect(reply, &QNetworkReply::finished, [this, reply, test]() {
            bool ok = false;
            QString detail;

            if (reply->error() == QNetworkReply::NoError) {
                int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
                QByteArray data = reply->readAll();

                if (status == test.expectedStatus) {
                    if (test.validator) {
                        ok = test.validator(data, detail);
                    } else {
                        ok = true;
                        detail = "OK";
                    }
                } else {
                    detail = QString("Status %1 (expected %2)").arg(status).arg(test.expectedStatus);
                }
            } else {
                detail = reply->errorString();
            }

            if (ok) {
                passed++;
                log(QString("PASS %1 - %2").arg(test.name).arg(detail), "success");
            } else {
                failed++;
                log(QString("FAIL %1 - %2").arg(test.name).arg(detail), "error");
            }

            testResults.append({test.name, ok, detail});
            reply->deleteLater();

            currentTest++;
            QTimer::singleShot(100, this, &ApiTestRunner::runNextTest);
        });
    }

private:
    struct Test {
        QString name;
        QString method;
        QString path;
        int expectedStatus;
        QJsonObject body;
        std::function<bool(const QByteArray&, QString&)> validator = nullptr;
    };

    QString apiBaseUrl;
    QNetworkAccessManager netManager;
    QVector<Test> tests;
    int currentTest = 0;
    int passed = 0;
    int failed = 0;
    bool running = false;
    QVector<std::tuple<QString, bool, QString>> testResults;
    int lastCreatedId = 0;

    void log(const QString& msg, const QString& level) {
        emit testLog(msg, level);
    }

    void setupTests() {
        tests.clear();

        tests.push_back({
            "Health Check",
            "GET", "/health", 200,
            {},
            [](const QByteArray& data, QString& detail) -> bool {
                QJsonDocument doc = QJsonDocument::fromJson(data);
                if (doc.isObject() && doc.object().value("status").toString() == "ok") {
                    detail = "Status OK, DB connected";
                    return true;
                }
                detail = "Invalid response";
                return false;
            }
        });

        tests.push_back({
            "Root Endpoint",
            "GET", "/", 200,
            {},
            [](const QByteArray& data, QString& detail) -> bool {
                QJsonDocument doc = QJsonDocument::fromJson(data);
                if (doc.isObject() && doc.object().contains("message")) {
                    detail = "API info OK";
                    return true;
                }
                detail = "Invalid response";
                return false;
            }
        });

        tests.push_back({
            "List Productos",
            "GET", "/api/productos", 200,
            {},
            [](const QByteArray& data, QString& detail) -> bool {
                QJsonDocument doc = QJsonDocument::fromJson(data);
                if (doc.isArray()) {
                    detail = QString("OK - %1 items").arg(doc.array().size());
                    return true;
                }
                detail = "Not an array";
                return false;
            }
        });

        tests.push_back({
            "Create Producto (valid)",
            "POST", "/api/productos", 201,
            QJsonObject{{"nombre", "Test Launcher"}, {"precio", 42.50}, {"descripcion", "Created from test"}},
            [this](const QByteArray& data, QString& detail) -> bool {
                QJsonDocument doc = QJsonDocument::fromJson(data);
                if (doc.isObject() && doc.object().contains("id")) {
                    lastCreatedId = doc.object().value("id").toInt();
                    detail = QString("Created ID %1").arg(lastCreatedId);
                    return true;
                }
                detail = "Missing ID";
                return false;
            }
        });

        tests.push_back({
            "Create Producto (missing name - 400)",
            "POST", "/api/productos", 400,
            QJsonObject{{"precio", 10}},
            nullptr
        });

        tests.push_back({
            "Create Producto (negative price - 400)",
            "POST", "/api/productos", 400,
            QJsonObject{{"nombre", "Test"}, {"precio", -5}},
            nullptr
        });

        tests.push_back({
            "Delete Producto",
            "DELETE", "/api/productos/0", 200,
            {},
            [this](const QByteArray& data, QString& detail) -> bool {
                QJsonDocument doc = QJsonDocument::fromJson(data);
                if (doc.isObject() && doc.object().contains("message")) {
                    detail = "Deleted OK";
                    return true;
                }
                detail = "Invalid response";
                return false;
            }
        });

        tests.push_back({
            "Delete Not Found (404)",
            "DELETE", "/api/productos/999999", 404,
            {},
            nullptr
        });

        tests.push_back({
            "Delete Invalid ID (400)",
            "DELETE", "/api/productos/abc", 400,
            {},
            nullptr
        });
    }
};

class LauncherWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit LauncherWindow(QWidget* parent = nullptr) : QMainWindow(parent) {
        setupUI();
        setupConnections();
        applyStyles();
        refreshStatus();
    }

private:
    QTabWidget* tabWidget = nullptr;

    QWidget* dockerTab = nullptr;
    QGridLayout* servicesGrid = nullptr;
    QWidget* servicesContainer = nullptr;
    QMap<QString, ServiceCard*> serviceCards;

    QPushButton* btnStart = nullptr;
    QPushButton* btnStop = nullptr;
    QPushButton* btnRestart = nullptr;
    QPushButton* btnBackup = nullptr;
    QPushButton* btnRestore = nullptr;
    QPushButton* btnRefresh = nullptr;
    QPushButton* btnLogs = nullptr;
    QPushButton* btnExit = nullptr;

    QLabel* lblApiStatus = nullptr;
    QTextEdit* dockerLog = nullptr;

    QWidget* testTab = nullptr;
    QTreeWidget* testTree = nullptr;
    QPushButton* btnRunTests = nullptr;
    QPushButton* btnClearTests = nullptr;
    QProgressBar* testProgress = nullptr;
    QLabel* testSummary = nullptr;
    QTextEdit* testLog = nullptr;

    QProcess* composeProcess = nullptr;
    QNetworkAccessManager* netManager = nullptr;
    QTimer* autoRefreshTimer = nullptr;
    ApiTestRunner* testRunner = nullptr;

    const QString PROJECT_DIR = "../..";
    const QString API_BASE_URL = "http://localhost:3000";

    const QStringList SERVICE_ORDER = {"postgres", "api"};
    const QMap<QString, QString> SERVICE_DISPLAY = {
        {"postgres", "PostgreSQL"},
        {"api", "API Node.js"}
    };

    void setupUI() {
        tabWidget = new QTabWidget(this);
        setCentralWidget(tabWidget);

        dockerTab = new QWidget();
        auto* dockerLayout = new QVBoxLayout(dockerTab);
        dockerLayout->setContentsMargins(20, 20, 20, 20);
        dockerLayout->setSpacing(16);

        auto* headerFrame = new QFrame();
        headerFrame->setObjectName("HeaderFrame");
        auto* headerLayout = new QVBoxLayout(headerFrame);
        headerLayout->setContentsMargins(0, 0, 0, 0);
        headerLayout->setSpacing(4);

        auto* title = new QLabel("API-POSTGRESQL");
        title->setObjectName("TitleLabel");

        auto* subtitle = new QLabel("Docker container manager");
        subtitle->setObjectName("SubtitleLabel");

        lblApiStatus = new QLabel("API: checking...");
        lblApiStatus->setObjectName("ApiStatusLabel");
        lblApiStatus->setAlignment(Qt::AlignRight);

        auto* titleRow = new QHBoxLayout();
        titleRow->addWidget(title);
        titleRow->addStretch();
        titleRow->addWidget(lblApiStatus);
        headerLayout->addLayout(titleRow);
        headerLayout->addWidget(subtitle);
        dockerLayout->addWidget(headerFrame);

        auto* servicesFrame = new QFrame();
        servicesFrame->setObjectName("ServicesFrame");
        auto* servicesLayout = new QVBoxLayout(servicesFrame);
        servicesLayout->setContentsMargins(0, 0, 0, 0);
        servicesLayout->setSpacing(12);

        auto* servicesTitle = new QLabel("Services");
        servicesTitle->setObjectName("SectionTitle");
        servicesLayout->addWidget(servicesTitle);

        servicesContainer = new QWidget();
        servicesGrid = new QGridLayout(servicesContainer);
        servicesGrid->setSpacing(16);
        servicesGrid->setColumnStretch(0, 1);
        servicesGrid->setColumnStretch(1, 1);

        for (int i = 0; i < SERVICE_ORDER.size(); ++i) {
            const QString& key = SERVICE_ORDER[i];
            ServiceCard* card = new ServiceCard(key, SERVICE_DISPLAY.value(key, key));
            serviceCards[key] = card;
            servicesGrid->addWidget(card, 0, i);
        }

        servicesLayout->addWidget(servicesContainer);
        dockerLayout->addWidget(servicesFrame);

        auto* actionsFrame = new QFrame();
        actionsFrame->setObjectName("ActionsFrame");
        auto* actionsLayout = new QHBoxLayout(actionsFrame);
        actionsLayout->setContentsMargins(0, 0, 0, 0);
        actionsLayout->setSpacing(10);

        btnStart = createActionButton("Start", "#27ae60", "#2ecc71", true);
        btnStop = createActionButton("Stop", "#c0392b", "#e74c3c");
        btnRestart = createActionButton("Restart", "#2980b9", "#3498db");
        btnBackup = createActionButton("Backup DB", "#f39c12", "#f1c40f");
        btnRestore = createActionButton("Restore", "#8e44ad", "#9b59b6");
        btnRefresh = createActionButton("Refresh", "#7f8c8d", "#95a5a6");
        btnLogs = createActionButton("Logs", "#34495e", "#2c3e50");
        btnExit = createActionButton("Exit", "#95a5a6", "#bdc3c7");

        actionsLayout->addWidget(btnStart);
        actionsLayout->addWidget(btnStop);
        actionsLayout->addWidget(btnRestart);
        actionsLayout->addWidget(btnBackup);
        actionsLayout->addWidget(btnRestore);
        actionsLayout->addStretch();
        actionsLayout->addWidget(btnLogs);
        actionsLayout->addWidget(btnRefresh);
        actionsLayout->addWidget(btnExit);
        dockerLayout->addWidget(actionsFrame);

        auto* logFrame = new QFrame();
        logFrame->setObjectName("LogFrame");
        auto* logLayout = new QVBoxLayout(logFrame);
        logLayout->setContentsMargins(0, 0, 0, 0);
        logLayout->setSpacing(8);

        auto* logHeader = new QHBoxLayout();
        auto* logTitle = new QLabel("Activity");
        logTitle->setObjectName("SectionTitle");
        logHeader->addWidget(logTitle);
        logHeader->addStretch();
        logLayout->addLayout(logHeader);

        dockerLog = new QTextEdit();
        dockerLog->setObjectName("LogOutput");
        dockerLog->setReadOnly(true);
        dockerLog->setMinimumHeight(140);
        dockerLog->setFont(QFontDatabase::systemFont(QFontDatabase::FixedFont));
        dockerLog->setFontPointSize(10);
        logLayout->addWidget(dockerLog);

        dockerLayout->addWidget(logFrame);

        tabWidget->addTab(dockerTab, "Docker");

        testTab = new QWidget();
        auto* testLayout = new QVBoxLayout(testTab);
        testLayout->setContentsMargins(20, 20, 20, 20);
        testLayout->setSpacing(12);

        auto* testHeader = new QHBoxLayout();
        auto* testTitle = new QLabel("API Test Suite");
        testTitle->setStyleSheet("font-size: 20px; font-weight: 700; color: #1a1a2e;");
        testHeader->addWidget(testTitle);
        testHeader->addStretch();

        testSummary = new QLabel("Ready");
        testSummary->setStyleSheet("font-size: 13px; font-weight: 600; padding: 6px 14px; border-radius: 16px; background: #e9ecef; color: #495057;");
        testHeader->addWidget(testSummary);
        testLayout->addLayout(testHeader);

        testTree = new QTreeWidget();
        testTree->setHeaderLabels({"Test", "Status", "Detail"});
        testTree->setColumnWidth(0, 250);
        testTree->setColumnWidth(1, 100);
        testTree->setAlternatingRowColors(true);
        testTree->setRootIsDecorated(false);
        testLayout->addWidget(testTree);

        testProgress = new QProgressBar();
        testProgress->setRange(0, 100);
        testProgress->setValue(0);
        testProgress->setTextVisible(true);
        testProgress->setFormat("Waiting...");
        testLayout->addWidget(testProgress);

        auto* testBtnLayout = new QHBoxLayout();
        testBtnLayout->setSpacing(10);

        btnRunTests = new QPushButton("Run Tests");
        btnRunTests->setMinimumHeight(40);
        btnRunTests->setStyleSheet("QPushButton { background: #27ae60; color: white; border: none; border-radius: 8px; font-size: 14px; font-weight: bold; padding: 8px 24px; } QPushButton:hover { background: #2ecc71; } QPushButton:disabled { background: #bdc3c7; }");
        btnRunTests->setCursor(Qt::PointingHandCursor);

        btnClearTests = new QPushButton("Clear");
        btnClearTests->setMinimumHeight(40);
        btnClearTests->setStyleSheet("QPushButton { background: #7f8c8d; color: white; border: none; border-radius: 8px; font-size: 14px; padding: 8px 24px; } QPushButton:hover { background: #95a5a6; }");
        btnClearTests->setCursor(Qt::PointingHandCursor);

        testBtnLayout->addWidget(btnRunTests);
        testBtnLayout->addWidget(btnClearTests);
        testBtnLayout->addStretch();
        testLayout->addLayout(testBtnLayout);

        auto* testLogFrame = new QFrame();
        testLogFrame->setObjectName("LogFrame");
        auto* testLogLayout = new QVBoxLayout(testLogFrame);
        testLogLayout->setContentsMargins(0, 0, 0, 0);
        testLogLayout->setSpacing(8);

        auto* testLogHeader = new QHBoxLayout();
        auto* testLogTitle = new QLabel("Test Log");
        testLogTitle->setObjectName("SectionTitle");
        testLogHeader->addWidget(testLogTitle);
        testLogHeader->addStretch();
        testLogLayout->addLayout(testLogHeader);

        testLog = new QTextEdit();
        testLog->setObjectName("LogOutput");
        testLog->setReadOnly(true);
        testLog->setMinimumHeight(140);
        testLog->setFont(QFontDatabase::systemFont(QFontDatabase::FixedFont));
        testLog->setFontPointSize(10);
        testLogLayout->addWidget(testLog);

        testLayout->addWidget(testLogFrame);

        tabWidget->addTab(testTab, "Tests");

        setWindowTitle("API-POSTGRESQL Launcher");
        resize(1000, 700);
        setMinimumSize(800, 600);
    }

    QPushButton* createActionButton(const QString& text, const QString& bg, const QString& hover, bool primary = false) {
        auto* btn = new QPushButton(text);
        btn->setCursor(Qt::PointingHandCursor);
        btn->setMinimumHeight(42);
        btn->setMinimumWidth(primary ? 140 : 120);
        btn->setFont(QFont("Segoe UI", 10, primary ? QFont::DemiBold : QFont::Medium));
        QString style = QString(
            "QPushButton { background-color: %1; color: white; border: none; border-radius: 8px; padding: 8px 16px; }"
            "QPushButton:hover { background-color: %2; }"
            "QPushButton:pressed { background-color: %1; }"
            "QPushButton:disabled { background-color: #bdc3c7; color: #ecf0f1; }"
        ).arg(bg, hover);
        btn->setStyleSheet(style);
        return btn;
    }

    void applyStyles() {
        setStyleSheet(R"(
            QMainWindow { background: #f8f9fa; }
            #HeaderFrame { background: transparent; }
            #TitleLabel { font-size: 28px; font-weight: 700; color: #1a1a2e; }
            #SubtitleLabel { font-size: 14px; color: #6c757d; }
            #ApiStatusLabel { font-size: 13px; font-weight: 600; padding: 6px 14px; border-radius: 16px; background: #fff3cd; color: #856404; }
            #ServicesFrame, #ActionsFrame, #LogFrame { background: transparent; }
            #SectionTitle { font-size: 15px; font-weight: 600; color: #343a40; }
            #ServiceCard { background: white; border: 1px solid #e9ecef; border-radius: 12px; }
            #ServiceCard[state="running"] { border-left: 4px solid #27ae60; }
            #ServiceCard[state="exited"] { border-left: 4px solid #c0392b; }
            #ServiceCard[state="starting"] { border-left: 4px solid #f39c12; }
            #ServiceCard[state="created"] { border-left: 4px solid #6c757d; }
            #ServiceName { color: #212529; }
            #ServiceState { color: #6c757d; }
            #ServiceHealth[health="healthy"] { color: #27ae60; font-weight: 600; }
            #ServiceHealth[health="unhealthy"] { color: #c0392b; font-weight: 600; }
            #ServiceHealth[health="starting"] { color: #f39c12; font-weight: 600; }
            #ServiceHealth[health="none"] { color: #6c757d; }
            #ServiceProgress { border: none; background: #e9ecef; border-radius: 2px; }
            #ServiceProgress::chunk { background: #27ae60; border-radius: 2px; }
            #LogOutput { background: #1e1e1e; color: #d4d4d4; border: 1px solid #333; border-radius: 8px; padding: 10px; }
            QScrollBar:vertical { background: #2d2d2d; width: 10px; border-radius: 5px; }
            QScrollBar::handle:vertical { background: #555; border-radius: 5px; min-height: 30px; }
            QScrollBar::handle:vertical:hover { background: #666; }
            QTreeWidget { background: white; border: 1px solid #e9ecef; border-radius: 8px; alternate-background-color: #f8f9fa; }
            QTreeWidget::item { padding: 8px; border-bottom: 1px solid #e9ecef; }
            QTreeWidget::item:selected { background: #e7f5ff; color: #1a1a2e; }
            QHeaderView::section { background: #f8f9fa; padding: 8px; border: none; border-bottom: 1px solid #e9ecef; font-weight: 600; color: #495057; }
            QProgressBar { border: 1px solid #e9ecef; border-radius: 8px; background: #f8f9fa; text-align: center; font-weight: 600; }
            QProgressBar::chunk { background: qlineargradient(x1:0, y1:0, x2:1, y2:0, stop:0 #27ae60, stop:1 #2ecc71); border-radius: 7px; }
            QTabWidget::pane { border: 1px solid #e9ecef; border-radius: 8px; background: white; }
            QTabBar::tab { background: #f8f9fa; border: 1px solid #e9ecef; border-bottom: none; border-top-left-radius: 8px; border-top-right-radius: 8px; padding: 10px 20px; margin-right: 4px; font-weight: 500; }
            QTabBar::tab:selected { background: white; border-bottom: 1px solid white; }
            QTabBar::tab:hover { background: #e9ecef; }
        )");
    }

    void setupConnections() {
        connect(btnStart, &QPushButton::clicked, this, &LauncherWindow::actionStart);
        connect(btnStop, &QPushButton::clicked, this, &LauncherWindow::actionStop);
        connect(btnRestart, &QPushButton::clicked, this, &LauncherWindow::actionRestart);
        connect(btnBackup, &QPushButton::clicked, this, &LauncherWindow::actionBackup);
        connect(btnRestore, &QPushButton::clicked, this, &LauncherWindow::actionRestore);
        connect(btnRefresh, &QPushButton::clicked, this, &LauncherWindow::refreshStatus);
        connect(btnLogs, &QPushButton::clicked, this, &LauncherWindow::actionShowLogs);
        connect(btnExit, &QPushButton::clicked, this, &QWidget::close);

        connect(btnRunTests, &QPushButton::clicked, this, &LauncherWindow::actionRunTests);
        connect(btnClearTests, &QPushButton::clicked, this, &LauncherWindow::actionClearTests);

        netManager = new QNetworkAccessManager(this);
        testRunner = new ApiTestRunner(API_BASE_URL, this);
        connect(testRunner, &ApiTestRunner::testLog, this, &LauncherWindow::logTest);
        connect(testRunner, &ApiTestRunner::testsStarted, this, &LauncherWindow::onTestsStarted);
        connect(testRunner, &ApiTestRunner::testsFinished, this, &LauncherWindow::onTestsFinished);
        connect(testRunner, &ApiTestRunner::testProgress, this, &LauncherWindow::onTestProgress);

        autoRefreshTimer = new QTimer(this);
        connect(autoRefreshTimer, &QTimer::timeout, this, &LauncherWindow::refreshStatus);

        populateTestTree();
    }

    void populateTestTree() {
        testTree->clear();
        QStringList testNames = {
            "Health Check",
            "Root Endpoint",
            "List Productos",
            "Create Producto (valid)",
            "Create Producto (missing name - 400)",
            "Create Producto (negative price - 400)",
            "Delete Producto",
            "Delete Not Found (404)",
            "Delete Invalid ID (400)"
        };
        for (const QString& name : testNames) {
            auto* item = new QTreeWidgetItem(QStringList{name, "PENDING", ""});
            item->setTextAlignment(1, Qt::AlignCenter);
            testTree->addTopLevelItem(item);
        }
    }

    void logDocker(const QString& msg, const QString& level) {
        QString timestamp = QTime::currentTime().toString("[HH:mm:ss] ");
        QString prefix;
        if (level == "error") prefix = "[ERROR] ";
        else if (level == "warn") prefix = "[WARN] ";
        else if (level == "success") prefix = "[OK] ";
        else prefix = "[INFO] ";
        dockerLog->append(timestamp + prefix + msg);
        dockerLog->verticalScrollBar()->setValue(dockerLog->verticalScrollBar()->maximum());
    }

    void logTest(const QString& msg, const QString& level) {
        QString timestamp = QTime::currentTime().toString("[HH:mm:ss] ");
        QString prefix;
        if (level == "error") prefix = "[FAIL] ";
        else if (level == "warn") prefix = "[WARN] ";
        else if (level == "success") prefix = "[PASS] ";
        else prefix = "[INFO] ";
        testLog->append(timestamp + prefix + msg);
        testLog->verticalScrollBar()->setValue(testLog->verticalScrollBar()->maximum());
    }

    void setApiStatus(const QString& text, const QString& bg, const QString& fg) {
        lblApiStatus->setText(text);
        lblApiStatus->setStyleSheet(QString("font-size: 13px; font-weight: 600; padding: 6px 14px; border-radius: 16px; background: %1; color: %2;").arg(bg, fg));
    }

    void setDockerButtonsEnabled(bool enabled) {
        btnStart->setEnabled(enabled);
        btnStop->setEnabled(enabled);
        btnRestart->setEnabled(enabled);
        btnBackup->setEnabled(enabled);
        btnRestore->setEnabled(enabled);
        btnRefresh->setEnabled(enabled);
        btnLogs->setEnabled(enabled);
    }

    void actionStart() {
        logDocker("Starting containers (docker compose up -d --build)...", "info");
        setDockerButtonsEnabled(false);
        setApiStatus("API: starting...", "#fff3cd", "#856404");

        QProcess cleanProc;
        cleanProc.setWorkingDirectory(PROJECT_DIR);
        cleanProc.start("docker", {"compose", "down", "-v", "--remove-orphans"});
        cleanProc.waitForFinished(10000);
        logDocker("Cleanup completed", "info");

        composeProcess = new QProcess(this);
        composeProcess->setWorkingDirectory(PROJECT_DIR);
        composeProcess->setProcessChannelMode(QProcess::MergedChannels);

        connect(composeProcess, &QProcess::readyReadStandardOutput, [this]() {
            QString output = composeProcess->readAllStandardOutput();
            for (const QString& line : output.split('\n', Qt::SkipEmptyParts)) {
                if (line.contains("Built") || line.contains("Started") || line.contains("Created") || line.contains("Pulling")) {
                    logDocker(line.trimmed(), "info");
                }
            }
        });

        connect(composeProcess, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished),
                [this](int exitCode, QProcess::ExitStatus) {
                    logDocker("Verifying container status...", "info");
                    QTimer::singleShot(2000, this, [this]() {
                        verifyContainersRunning();
                    });
                    composeProcess->deleteLater();
                    composeProcess = nullptr;
                });

        composeProcess->start("docker", {"compose", "up", "-d", "--build"});
        if (!composeProcess->waitForStarted(5000)) {
            logDocker("Failed to start docker-compose", "error");
            setDockerButtonsEnabled(true);
            composeProcess->deleteLater();
            composeProcess = nullptr;
        }
    }

    void verifyContainersRunning() {
        QProcess psProc;
        psProc.setWorkingDirectory(PROJECT_DIR);
        psProc.start("docker", {"compose", "ps", "--format", "json"});
        if (!psProc.waitForFinished(5000)) {
            logDocker("Status check failed", "error");
            setApiStatus("API: Error", "#f8d7da", "#721c24");
            setDockerButtonsEnabled(true);
            return;
        }

        QString output = psProc.readAllStandardOutput();
        bool allRunning = true;
        int runningCount = 0;

        for (const QString& line : output.split('\n', Qt::SkipEmptyParts)) {
            QJsonDocument doc = QJsonDocument::fromJson(line.toUtf8());
            if (!doc.isObject()) continue;
            QJsonObject obj = doc.object();
            QString state = obj.value("State").toString();
            if (state == "running") {
                runningCount++;
            } else {
                allRunning = false;
            }
        }

        if (allRunning && runningCount >= 2) {
            logDocker(QString("Containers running (%1 services)").arg(runningCount), "success");
            autoRefreshTimer->start(2000);
            refreshStatus();
        } else {
            logDocker("Not all containers running", "error");
            setApiStatus("API: Error", "#f8d7da", "#721c24");
        }
        setDockerButtonsEnabled(true);
    }

    void actionStop() {
        logDocker("Stopping services...", "warn");
        setDockerButtonsEnabled(false);
        autoRefreshTimer->stop();

        QProcess stopProc;
        stopProc.setWorkingDirectory(PROJECT_DIR);
        stopProc.start("docker", {"compose", "down", "-v", "--remove-orphans"});
        stopProc.waitForFinished(30000);

        QString output = stopProc.readAllStandardOutput();
        if (!output.trimmed().isEmpty()) logDocker(output.trimmed(), "info");

        logDocker("Services stopped and volumes cleaned", "success");
        setApiStatus("API: Stopped", "#f8f9fa", "#6c757d");
        setDockerButtonsEnabled(true);
        refreshStatus();
    }

    void actionRestart() {
        logDocker("Restarting services...", "warn");
        actionStop();
        QTimer::singleShot(1000, this, &LauncherWindow::actionStart);
    }

    void actionShowLogs() {
        logDocker("Fetching logs...", "info");
        QProcess logsProc;
        logsProc.setWorkingDirectory(PROJECT_DIR);
        logsProc.start("docker", {"compose", "logs", "--tail=100"});
        logsProc.waitForFinished(10000);
        QString output = logsProc.readAllStandardOutput();
        if (!output.trimmed().isEmpty()) {
            for (const QString& line : output.split('\n', Qt::SkipEmptyParts)) {
                logDocker(line.trimmed(), "info");
            }
        } else {
            logDocker("(no logs)", "warn");
        }
    }

    void actionBackup() {
        logDocker("Starting database backup...", "info");
        btnBackup->setEnabled(false);
        btnRestore->setEnabled(false);

        QString timestamp = QDateTime::currentDateTime().toString("yyyyMMdd_HHmmss");
        QString backupFile = QString("backup_%1.sql").arg(timestamp);
        QString backupPath = QDir(PROJECT_DIR).filePath(backupFile);

        QProcess backupProc;
        backupProc.setWorkingDirectory(PROJECT_DIR);
        QStringList args = {"compose", "exec", "-T", "postgres", "pg_dump", "-U", "postgres", "-d", "mi_api_db"};
        backupProc.start("docker", args);

        if (!backupProc.waitForFinished(60000)) {
            logDocker("Backup timeout (60s)", "error");
            btnBackup->setEnabled(true);
            btnRestore->setEnabled(true);
            return;
        }

        QString output = backupProc.readAllStandardOutput();
        QString error = backupProc.readAllStandardError();

        if (backupProc.exitCode() == 0 && !output.trimmed().isEmpty()) {
            QFile file(backupPath);
            if (file.open(QIODevice::WriteOnly | QIODevice::Text)) {
                QTextStream out(&file);
                out << output;
                file.close();
                logDocker(QString("Backup completed: %1 (%2 KB)").arg(backupFile).arg(output.size() / 1024), "success");
            } else {
                logDocker("Error saving backup file", "error");
            }
        } else {
            logDocker(QString("Backup failed: %1").arg(error.trimmed()), "error");
        }

        btnBackup->setEnabled(true);
        btnRestore->setEnabled(true);
    }

    void actionRestore() {
        QString filePath = QFileDialog::getOpenFileName(this, "Select backup file", PROJECT_DIR, "SQL Files (*.sql)");
        if (filePath.isEmpty()) return;

        logDocker(QString("Restoring from: %1").arg(QFileInfo(filePath).fileName()), "warn");
        btnBackup->setEnabled(false);
        btnRestore->setEnabled(false);

        QFile file(filePath);
        if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
            logDocker("Error reading backup file", "error");
            btnBackup->setEnabled(true);
            btnRestore->setEnabled(true);
            return;
        }
        QString sqlContent = file.readAll();
        file.close();

        if (sqlContent.trimmed().isEmpty()) {
            logDocker("Backup file empty", "error");
            btnBackup->setEnabled(true);
            btnRestore->setEnabled(true);
            return;
        }

        auto ret = QMessageBox::warning(this, "Confirm Restore",
            "This will REPLACE the current database.\nContinue?",
            QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
        if (ret != QMessageBox::Yes) {
            logDocker("Restore cancelled", "info");
            btnBackup->setEnabled(true);
            btnRestore->setEnabled(true);
            return;
        }

        QProcess restoreProc;
        restoreProc.setWorkingDirectory(PROJECT_DIR);
        QStringList args = {"compose", "exec", "-T", "postgres", "psql", "-U", "postgres", "-d", "mi_api_db"};
        restoreProc.start("docker", args);

        if (!restoreProc.waitForStarted(5000)) {
            logDocker("Failed to start psql", "error");
            btnBackup->setEnabled(true);
            btnRestore->setEnabled(true);
            return;
        }

        restoreProc.write(sqlContent.toUtf8());
        restoreProc.closeWriteChannel();

        if (!restoreProc.waitForFinished(60000)) {
            logDocker("Restore timeout (60s)", "error");
        } else {
            QString error = restoreProc.readAllStandardError();
            if (restoreProc.exitCode() == 0) {
                logDocker("Restore completed", "success");
                refreshStatus();
            } else {
                logDocker(QString("Restore failed: %1").arg(error.trimmed()), "error");
            }
        }

        btnBackup->setEnabled(true);
        btnRestore->setEnabled(true);
    }

    void refreshStatus() {
        QProcess psProc;
        psProc.setWorkingDirectory(PROJECT_DIR);
        psProc.start("docker", {"compose", "ps", "--format", "json"});
        if (!psProc.waitForFinished(5000)) {
            logDocker("Status check timeout", "warn");
            for (auto card : serviceCards) card->updateStatus("unknown", "none");
        } else {
            parseComposeStatus(psProc.readAllStandardOutput());
        }
        checkApiHealth();
    }

    void parseComposeStatus(const QString& jsonOutput) {
        QSet<QString> seen;
        for (const QString& line : jsonOutput.split('\n', Qt::SkipEmptyParts)) {
            QJsonDocument doc = QJsonDocument::fromJson(line.toUtf8());
            if (!doc.isObject()) continue;
            QJsonObject obj = doc.object();
            QString name = obj.value("Service").toString();
            QString state = obj.value("State").toString();
            QString health = obj.value("Health").toString();
            if (health.isEmpty()) health = "none";
            seen.insert(name);
            if (serviceCards.contains(name)) {
                serviceCards[name]->updateStatus(state, health);
            }
        }
        for (const QString& key : SERVICE_ORDER) {
            if (!seen.contains(key) && serviceCards.contains(key)) {
                serviceCards[key]->updateStatus("exited", "none");
            }
        }
    }

    void checkApiHealth() {
        QNetworkRequest request{QUrl(API_BASE_URL + "/health")};
        QNetworkReply* reply = netManager->get(request);
        connect(reply, &QNetworkReply::finished, [this, reply]() {
            if (reply->error() == QNetworkReply::NoError) {
                QByteArray data = reply->readAll();
                QJsonDocument doc = QJsonDocument::fromJson(data);
                if (doc.isObject() && doc.object().value("status").toString() == "ok") {
                    setApiStatus("API: OK", "#d4edda", "#155724");
                    reply->deleteLater();
                    return;
                }
                setApiStatus("API: Degraded", "#fff3cd", "#856404");
            } else {
                setApiStatus("API: Down", "#f8d7da", "#721c24");
            }
            reply->deleteLater();
        });
    }

    void actionRunTests() {
        btnRunTests->setEnabled(false);
        btnClearTests->setEnabled(false);
        testProgress->setValue(0);
        testProgress->setFormat("Starting...");
        testSummary->setText("Running tests...");
        testSummary->setStyleSheet("font-size: 13px; font-weight: 600; padding: 6px 14px; border-radius: 16px; background: #fff3cd; color: #856404;");
        testLog->clear();
        populateTestTree();
        testRunner->runTests();
    }

    void actionClearTests() {
        testLog->clear();
        populateTestTree();
        testProgress->setValue(0);
        testProgress->setFormat("Waiting...");
        testSummary->setText("Ready");
        testSummary->setStyleSheet("font-size: 13px; font-weight: 600; padding: 6px 14px; border-radius: 16px; background: #e9ecef; color: #495057;");
    }

    void onTestsStarted() {
        logTest("Test suite started", "info");
    }

    void onTestProgress(int current, int total, const QString& name) {
        int pct = (current * 100) / total;
        testProgress->setValue(pct);
        testProgress->setFormat(QString("%1/%2 - %3").arg(current).arg(total).arg(name));

        if (current > 0 && current <= testTree->topLevelItemCount()) {
            auto* item = testTree->topLevelItem(current - 1);
            if (item) item->setText(1, "RUNNING");
        }
    }

    void onTestsFinished(int passed, int failed) {
        btnRunTests->setEnabled(true);
        btnClearTests->setEnabled(true);
        testProgress->setValue(100);
        testProgress->setFormat(QString("Done: %1 PASS, %2 FAIL").arg(passed).arg(failed));

        if (failed == 0) {
            testSummary->setText(QString("All tests passed (%1/%2)").arg(passed).arg(passed + failed));
            testSummary->setStyleSheet("font-size: 13px; font-weight: 600; padding: 6px 14px; border-radius: 16px; background: #d4edda; color: #155724;");
        } else {
            testSummary->setText(QString("%1 failed of %2").arg(failed).arg(passed + failed));
            testSummary->setStyleSheet("font-size: 13px; font-weight: 600; padding: 6px 14px; border-radius: 16px; background: #f8d7da; color: #721c24;");
        }
    }

    void closeEvent(QCloseEvent* event) override {
        if (autoRefreshTimer->isActive() || (composeProcess && composeProcess->state() == QProcess::Running)) {
            auto ret = QMessageBox::question(this, "Exit",
                "Stop containers before exit?",
                QMessageBox::Yes | QMessageBox::No | QMessageBox::Cancel,
                QMessageBox::Yes);
            if (ret == QMessageBox::Cancel) { event->ignore(); return; }
            if (ret == QMessageBox::Yes) actionStop();
        }
        event->accept();
    }
};

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    app.setStyle("Fusion");
    app.setFont(QFont("Segoe UI", 9));

    LauncherWindow window;
    window.show();
    return app.exec();
}

#include "launcher.moc"