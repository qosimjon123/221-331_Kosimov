#include "loginwindow.h"
#include <QApplication>
#include <QCloseEvent>
#include <QEventLoop>
#include <QScreen>
#include <QMessageBox>
#include <QRegularExpression>
#include <QRegularExpressionValidator>
LoginWindow::LoginWindow(QWidget *parent) 
    : QWidget(parent), unlockMode(false) {
    setupUI();
    centerWindow();
}
LoginWindow::~LoginWindow() {
}
void LoginWindow::setupUI() {
    setWindowTitle("Менеджер паролей - Аутентификация");
    setFixedSize(350, 200);
    
    
    titleLabel = new QLabel("Введите PIN-код для доступа:");
    titleLabel->setAlignment(Qt::AlignCenter);
    titleLabel->setStyleSheet("font-size: 14px; font-weight: bold; margin: 10px;");
    
    pinEdit = new QLineEdit();
    pinEdit->setEchoMode(QLineEdit::Password);
    pinEdit->setPlaceholderText("PIN-код");
    pinEdit->setMaxLength(20);
    pinEdit->setAlignment(Qt::AlignCenter);
    pinEdit->setStyleSheet("font-size: 16px; padding: 8px; border: 2px solid #ccc; border-radius: 5px;");
    
    
    pinEdit->setValidator(new QRegularExpressionValidator(
        QRegularExpression(QStringLiteral("[a-zA-Z0-9]+")), this));
    
    loginButton = new QPushButton("Войти");
    loginButton->setStyleSheet("font-size: 14px; padding: 10px; background-color: #4CAF50; color: white; border: none; border-radius: 5px;");
    loginButton->setEnabled(false);
    
    statusLabel = new QLabel();
    statusLabel->setAlignment(Qt::AlignCenter);
    statusLabel->setStyleSheet("color: red; font-size: 12px;");
    
    
    mainLayout = new QVBoxLayout();
    
    mainLayout->addWidget(titleLabel);
    mainLayout->addWidget(pinEdit);
    mainLayout->addWidget(loginButton);
    mainLayout->addWidget(statusLabel);
    
    mainLayout->setSpacing(15);
    mainLayout->setContentsMargins(20, 20, 20, 20);
    
    setLayout(mainLayout);
    
    
    connect(pinEdit, &QLineEdit::textChanged, this, &LoginWindow::onPinChanged);
    connect(loginButton, &QPushButton::clicked, this, &LoginWindow::onLoginClicked);
    connect(pinEdit, &QLineEdit::returnPressed, this, &LoginWindow::onLoginClicked);
    
    
    pinEdit->setFocus();
}
void LoginWindow::centerWindow() {
    QScreen* screen = QApplication::primaryScreen();
    QRect screenGeometry = screen->geometry();
    int x = (screenGeometry.width() - width()) / 2;
    int y = (screenGeometry.height() - height()) / 2;
    move(x, y);
}
QString LoginWindow::showUnlockDialog() {
    unlockMode = true;
    titleLabel->setText(QStringLiteral("Введите PIN-код для разблокировки записи:"));
    setWindowTitle(QStringLiteral("Разблокировка учетной записи"));
    loginButton->setText(QStringLiteral("Разблокировать"));
    pinEdit->clear();
    statusLabel->clear();
    currentPin.clear();
    /* Отдельное top-level окно без родителя — иначе на Windows модальный ввод часто «молчит». */
    setParent(nullptr);
    setWindowFlags(Qt::Dialog | Qt::WindowTitleHint | Qt::WindowCloseButtonHint);
    setWindowModality(Qt::ApplicationModal);
    centerWindow();
    show();
    raise();
    activateWindow();
    pinEdit->setFocus();
    QEventLoop loop;
    m_unlockLoop = &loop;
    loop.exec();
    m_unlockLoop = nullptr;
    unlockMode = false;
    hide();
    return currentPin;
}
QString LoginWindow::getPin() const {
    return currentPin;
}
void LoginWindow::showError(const QString& message) {
    statusLabel->setText(message);
    pinEdit->clear();
    pinEdit->setFocus();
}
void LoginWindow::clear() {
    unlockMode = false;
    currentPin.clear();
    pinEdit->clear();
    statusLabel->clear();
    loginButton->setEnabled(false);
    titleLabel->setText(QStringLiteral("Введите PIN-код для доступа:"));
    setWindowTitle(QStringLiteral("Менеджер паролей - Аутентификация"));
    setWindowModality(Qt::NonModal);
    pinEdit->setFocus();
}
void LoginWindow::onPinChanged() {
    QString pin = pinEdit->text().trimmed();
    loginButton->setEnabled(!pin.isEmpty());
}
void LoginWindow::onLoginClicked() {
    QString pin = pinEdit->text().trimmed();
    
    if (pin.isEmpty()) {
        showError("PIN-код не может быть пустым");
        return;
    }
    
    currentPin = pin;
    if (unlockMode) {
        emit unlockRequested(pin);
        if (m_unlockLoop) {
            m_unlockLoop->quit();
        }
        return;
    }
    emit pinEntered(pin);
}
void LoginWindow::closeEvent(QCloseEvent *event)
{
    if (unlockMode && m_unlockLoop) {
        currentPin.clear();
        m_unlockLoop->quit();
        event->accept();
        return;
    }
    QWidget::closeEvent(event);
}
