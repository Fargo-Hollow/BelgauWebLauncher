#include "mainwindow.h"

#include <QApplication>
#include <QWidget>
#include <QVBoxLayout>
#include <QPushButton>
#include <QDesktopServices>
#include <QUrl>
#include <QTimer>
#include <QScreen>
#include <QDebug>
#include <windows.h>
#include <tlhelp32.h>

class Launcher : public QWidget {
    Q_OBJECT

private:
    QWidget *menuWidget;
    QWidget *floatingButton;
    QTimer *checkTimer;
    QTimer *autoReturnTimer;
    bool browserOpen;
    QPushButton *backBtn;

    const double BUTTON_WIDTH_PERCENT = 0.4;
    const double BUTTON_HEIGHT_PERCENT = 0.15;
    const double BUTTON_TOP_PERCENT = 0.05;
    const double BUTTON_LEFT_PERCENT = 0.3;

    // ======== ФУНКЦИЯ ПОЛНОГО ЗАКРЫТИЯ БРАУЗЕРА ========
    void killBrowserCompletely(const wchar_t* processName) {
        HANDLE hSnapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
        if (hSnapshot == INVALID_HANDLE_VALUE) return;

        PROCESSENTRY32W pe;
        pe.dwSize = sizeof(PROCESSENTRY32W);

        if (Process32FirstW(hSnapshot, &pe)) {
            do {
                if (_wcsicmp(pe.szExeFile, processName) == 0) {
                    HANDLE hProcess = OpenProcess(PROCESS_TERMINATE, FALSE, pe.th32ProcessID);
                    if (hProcess) {
                        TerminateProcess(hProcess, 0);
                        CloseHandle(hProcess);
                        qDebug() << "Убит процесс:" << QString::fromWCharArray(processName);
                    }
                }
            } while (Process32NextW(hSnapshot, &pe));
        }

        CloseHandle(hSnapshot);
    }

    // Функция для закрытия ВСЕХ браузеров (включая Яндекс)
    void closeAllBrowsers() {
        qDebug() << "Закрываю все браузеры...";

        // Убиваем все процессы браузеров
        killBrowserCompletely(L"chrome.exe");
        killBrowserCompletely(L"msedge.exe");
        killBrowserCompletely(L"firefox.exe");
        killBrowserCompletely(L"yandex.exe");        // Основной процесс Яндекс.Браузера
        killBrowserCompletely(L"browser.exe");       // Дочерние процессы Яндекс.Браузера

        // Повторяем для надежности
        Sleep(200);
        killBrowserCompletely(L"chrome.exe");
        killBrowserCompletely(L"msedge.exe");
        killBrowserCompletely(L"firefox.exe");
        killBrowserCompletely(L"yandex.exe");
        killBrowserCompletely(L"browser.exe");

        // Даем время на закрытие
        Sleep(500);

        qDebug() << "Все браузеры закрыты";
    }

public:
    Launcher() : browserOpen(false) {
        showFullScreen();

        QScreen *screen = QGuiApplication::primaryScreen();
        QRect screenGeometry = screen->geometry();
        int screenWidth = screenGeometry.width();
        int screenHeight = screenGeometry.height();

        QVBoxLayout *mainLayout = new QVBoxLayout(this);
        mainLayout->setContentsMargins(0, 0, 0, 0);

        // ======== МЕНЮ ========
        menuWidget = new QWidget();
        menuWidget->setStyleSheet("background-color: black;");
        QVBoxLayout *menuLayout = new QVBoxLayout(menuWidget);
        menuLayout->setSpacing(2);
        menuLayout->setContentsMargins(2, 2, 2, 2);

        int menuFontSize = screenHeight * 0.06;

        QString btnStyle = QString(
                               "QPushButton {"
                               "    background-color: #404040;"
                               "    color: white;"
                               "    border: 2px solid #606060;"
                               "    border-radius: 15px;"
                               "    font-size: %1px;"
                               "    font-weight: bold;"
                               "    min-height: %2px;"
                               "}"
                               "QPushButton:hover {"
                               "    background-color: #606060;"
                               "    border: 4px solid white;"
                               "    font-size: %3px;"
                               "}"
                               ).arg(menuFontSize)
                               .arg(int(screenHeight * 0.2))
                               .arg(int(menuFontSize * 1.1));

        QPushButton *btn1 = new QPushButton("🏛 САЙТ БЕЛГАУ");
        btn1->setStyleSheet(btnStyle);
        btn1->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);

        QPushButton *btn2 = new QPushButton("📅 РАСПИСАНИЕ");
        btn2->setStyleSheet(btnStyle);
        btn2->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);

        QPushButton *btn3 = new QPushButton("📞 ТЕЛЕФОННЫЙ\nСПРАВОЧНИК");
        btn3->setStyleSheet(btnStyle);
        btn3->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);

        menuLayout->addWidget(btn1);
        menuLayout->addWidget(btn2);
        menuLayout->addWidget(btn3);

        mainLayout->addWidget(menuWidget);

        // ======== ПЛАВАЮЩАЯ КНОПКА ВОЗВРАТА ========
        floatingButton = new QWidget();
        floatingButton->setWindowFlags(Qt::WindowStaysOnTopHint | Qt::FramelessWindowHint | Qt::Tool);
        floatingButton->setAttribute(Qt::WA_TranslucentBackground);

        int buttonWidth = int(screenWidth * BUTTON_WIDTH_PERCENT);
        int buttonHeight = int(screenHeight * BUTTON_HEIGHT_PERCENT);
        int buttonLeft = int(screenWidth * BUTTON_LEFT_PERCENT);
        int buttonTop = int(screenHeight * BUTTON_TOP_PERCENT);

        floatingButton->setGeometry(buttonLeft, buttonTop, buttonWidth, buttonHeight);

        int backFontSize = int(screenHeight * 0.03);

        backBtn = new QPushButton("НАЖМИ ЧТОБЫ ВЕРНУТЬСЯ", floatingButton);
        backBtn->setGeometry(0, 0, buttonWidth, buttonHeight);
        backBtn->setStyleSheet(QString(
                                   "QPushButton {"
                                   "    background-color: rgba(42, 95, 42, 220);"
                                   "    color: white;"
                                   "    border: 4px solid white;"
                                   "    border-radius: %1px;"
                                   "    font-size: %2px;"
                                   "    font-weight: bold;"
                                   "}"
                                   "QPushButton:hover {"
                                   "    background-color: rgba(58, 122, 58, 255);"
                                   "    border: 6px solid yellow;"
                                   "    font-size: %3px;"
                                   "}"
                                   ).arg(buttonHeight * 0.1)
                                   .arg(backFontSize)
                                   .arg(int(backFontSize * 1.1)));

        floatingButton->hide();

        // ======== ТАЙМЕР АВТОВОЗВРАТА ========
        autoReturnTimer = new QTimer(this);
        autoReturnTimer->setSingleShot(true);

        // Функция возврата в меню
        auto returnToMenu = [this]() {
            qDebug() << "Возврат в меню...";

            floatingButton->hide();
            browserOpen = false;
            autoReturnTimer->stop();

            // Закрываем ВСЕ браузеры принудительно
            closeAllBrowsers();

            this->showFullScreen();
            this->raise();
            this->activateWindow();
        };

        connect(autoReturnTimer, &QTimer::timeout, returnToMenu);

        // ======== ФУНКЦИИ ОТКРЫТИЯ ССЫЛОК ========

        auto openWebsite = [this, returnToMenu](const QString &url) {
            qDebug() << "Открываю сайт:" << url;

            // Закрываем старые браузеры
            closeAllBrowsers();

            floatingButton->show();
            floatingButton->raise();
            browserOpen = true;

            // Запускаем таймер автовозврата на 5 минут
            autoReturnTimer->start(3000);

            ShellExecuteA(NULL, "open", url.toStdString().c_str(), NULL, NULL, SW_SHOWMAXIMIZED);
        };

        auto openPDF = [this, returnToMenu](const QString &url) {
            qDebug() << "Открываю PDF:" << url;

            // Закрываем старые браузеры
            closeAllBrowsers();

            floatingButton->show();
            floatingButton->raise();
            browserOpen = true;

            // Запускаем таймер автовозврата на 5 минут
            autoReturnTimer->start(3000);

            QDesktopServices::openUrl(QUrl(url));
        };

        // ======== ПОДКЛЮЧЕНИЯ ========
        connect(btn1, &QPushButton::clicked, [this, openWebsite]() {
            openWebsite("https://belgau.ru/");
        });

        connect(btn2, &QPushButton::clicked, [this, openWebsite]() {
            openWebsite("https://ra.belgau.ru/schedule/student");
        });

        connect(btn3, &QPushButton::clicked, [this, openPDF]() {
            openPDF("https://belgau.ru/upload/2025/Телефонный%20справочник.pdf");
        });

        connect(backBtn, &QPushButton::clicked, [this, returnToMenu]() {
            returnToMenu();
        });

        // Таймер для гарантии, что кнопка всегда сверху
        checkTimer = new QTimer(this);
        connect(checkTimer, &QTimer::timeout, [this]() {
            if (floatingButton->isVisible() && browserOpen) {
                floatingButton->raise();
                HWND hwndFloating = (HWND)floatingButton->winId();
                SetWindowPos(hwndFloating, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE);
            }
        });
        checkTimer->start(100);
    }

    ~Launcher() {
        closeAllBrowsers();
    }
};

#include "main.moc"

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);

    Launcher window;
    window.show();

    return app.exec();
}
