#ifndef LOGINWINDOW_H
#define LOGINWINDOW_H
#include <QWidget>
#include <QLineEdit>
#include <QPushButton>
#include <QLabel>
#include <QVBoxLayout>
#include <QHBoxLayout>
class QEventLoop;
class QCloseEvent;
class LoginWindow : public QWidget {
    Q_OBJECT
public:
    explicit LoginWindow(QWidget *parent = nullptr);
    ~LoginWindow();
    
    
    QString showUnlockDialog();
    
    
    QString getPin() const;
    
    
    void showError(const QString& message);
    /** Сброс полей и заголовков перед повторным входом (например после выхода). */
    void clear();
signals:
    void pinEntered(const QString& pin);
    void unlockRequested(const QString& pin);
    
private slots:
    void onLoginClicked();
    void onPinChanged();
    
protected:
    void closeEvent(QCloseEvent *event) override;
private:
    void setupUI();
    void centerWindow();
    
    QLineEdit* pinEdit;
    QPushButton* loginButton;
    QLabel* titleLabel;
    QLabel* statusLabel;
    QVBoxLayout* mainLayout;
    QHBoxLayout* buttonLayout;
    
    QString currentPin;
    bool unlockMode;
    /** Активен только внутри showUnlockDialog — для выхода из QEventLoop. */
    QEventLoop *m_unlockLoop = nullptr;
};
#endif 
