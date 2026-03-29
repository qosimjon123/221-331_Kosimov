#include <QApplication>
#include <QCoreApplication>
#include <QFile>
#include <QMessageBox>
#include <QDir>
#include "loginwindow.h"
#include "credentialswindow.h"
#include "encryptionmanager.h"
#include "memoryprotection.h"
#include "antidebug.h"
#include "integritycheck.h"
static QString credentialsFilePath()
{
    const QString name = QStringLiteral("data/credentials.json.enc");
    const QString appDir = QCoreApplication::applicationDirPath();
    QString p = QDir(appDir).filePath(name);
    if (QFile::exists(p)) {
        return p;
    }
    p = QDir(appDir).absoluteFilePath(QStringLiteral("../data/credentials.json.enc"));
    if (QFile::exists(p)) {
        return p;
    }
    p = QDir(QDir::currentPath()).filePath(name);
    if (QFile::exists(p)) {
        return p;
    }
    QDir up(QDir::currentPath());
    for (int i = 0; i < 4; ++i) {
        p = up.filePath(name);
        if (QFile::exists(p)) {
            return p;
        }
        if (!up.cdUp()) {
            break;
        }
    }
    return QDir(appDir).filePath(name);
}
class PasswordManager : public QObject {
    Q_OBJECT
public:
    PasswordManager(QObject* parent = nullptr) : QObject(parent) {
        encryptionManager = new EncryptionManager();
        memoryProtection = new MemoryProtection();
        antiDebug = new AntiDebug();
        integrityCheck = new IntegrityCheck();
        
        loginWindow = nullptr;
        credentialsWindow = nullptr;
    }
    
    ~PasswordManager() {
        delete encryptionManager;
        delete memoryProtection;
        delete antiDebug;
        delete integrityCheck;
        delete loginWindow;
        delete credentialsWindow;
    }
    
    int run() {
        
        if (!integrityCheck->checkCodeIntegrity()) {
            return -1;
        }
        
        
        if (!antiDebug->performDebugCheck()) {
            return -1;
        }

        loginWindow = new LoginWindow();
        connect(loginWindow, &LoginWindow::pinEntered, this, &PasswordManager::onPinEntered);
        
        loginWindow->show();
        
        return 0;
    }
private slots:
    void onPinEntered(const QString& pin) {
        
        const QString dataPath = credentialsFilePath();
        std::vector<Credential> credentials;
        if (!QFile::exists(dataPath)) {
            loginWindow->showError(
                QStringLiteral("Файл хранилища не найден:\n%1\n"
                               "Скопируйте data/ рядом с exe или запустите из каталога проекта.")
                    .arg(dataPath));
            return;
        }
        if (!encryptionManager->decryptFile(dataPath, pin, credentials)) {
            loginWindow->showError(
                QStringLiteral("Неверный PIN или повреждённый файл credentials.json.enc.\n"
                               "Пересоздайте хранилище: python tools/encrypt_vault.py (см. README)."));
            return;
        }
        
        
        loginWindow->hide();
        
        
        credentialsWindow = new CredentialsWindow();
        credentialsWindow->setEncryptionManager(encryptionManager);
        credentialsWindow->setCredentials(credentials);
        
        connect(credentialsWindow, &CredentialsWindow::logoutRequested, this, &PasswordManager::onLogoutRequested);
        connect(credentialsWindow, &CredentialsWindow::unlockRequested, this, &PasswordManager::onUnlockRequested);
        
        credentialsWindow->show();
    }
    
    void onLogoutRequested() {
        if (credentialsWindow) {
            credentialsWindow->secureCleanup();
            credentialsWindow->hide();
            delete credentialsWindow;
            credentialsWindow = nullptr;
        }
        
        if (loginWindow) {
            loginWindow->clear();
            loginWindow->show();
        }
        
        
        memoryProtection->secureCleanup();
    }
    
    void onUnlockRequested(int credentialIndex) {
        
        LoginWindow unlockDialog;
        QString pin = unlockDialog.showUnlockDialog();
        
        if (!pin.isEmpty()) {
            
            
            QMessageBox::information(nullptr, "Разблокировка", 
                                   QString("Учетная запись #%1 разблокирована").arg(credentialIndex + 1));
        }
    }
private:
    EncryptionManager* encryptionManager;
    MemoryProtection* memoryProtection;
    AntiDebug* antiDebug;
    IntegrityCheck* integrityCheck;
    
    LoginWindow* loginWindow;
    CredentialsWindow* credentialsWindow;
};
int main(int argc, char *argv[]) {
    QApplication app(argc, argv);
    
    
    app.setApplicationName("Password Manager");
    app.setApplicationVersion("1.0");
    app.setOrganizationName("Security Lab");
    
    PasswordManager manager;
    int result = manager.run();
    
    if (result != 0) {
        return result;
    }
    
    return app.exec();
}
#include "main.moc"
