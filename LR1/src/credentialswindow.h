#ifndef CREDENTIALSWINDOW_H
#define CREDENTIALSWINDOW_H
#include <QWidget>
#include <QTableWidget>
#include <QLineEdit>
#include <QPushButton>
#include <QLabel>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QMessageBox>
#include <vector>
#include "credential.h"
class EncryptionManager;
class CredentialsWindow : public QWidget {
    Q_OBJECT
public:
    explicit CredentialsWindow(QWidget *parent = nullptr);
    ~CredentialsWindow();
    
    
    QString maskData(const QString& data);
    
    
    void secureCleanup();
    
    
    void setCredentials(const std::vector<Credential>& credentials);
    void setEncryptionManager(EncryptionManager *manager);
    
    
    void clearTable();
    
signals:
    void logoutRequested();
    void unlockRequested(int credentialIndex);
    
private slots:
    void onFilterChanged();
    void onRowSelected(int row, int column);
    void onCurrentCellChanged(int currentRow, int currentColumn, int previousRow,
                              int previousColumn);
    void onTableSelectionChanged();
    void onShowCredentialsClicked();
    void onCopyLoginClicked();
    void onCopyPasswordClicked();
    void onLogoutClicked();
    
private:
    void setupUI();
    void setupTable();
    void populateTable(const std::vector<Credential>& credentials);
    void filterTable(const QString& filterText);
    int getOriginalRow(int visibleRow);
    void updateButtonsState();
    /** Текущая видимая строка: из таблицы (предпочтительно) или кэш. */
    int visibleRowForAction() const;
    void selectFirstRowIfAny();
    
    QTableWidget* credentialsTable;
    QLineEdit* filterEdit;
    QPushButton* showCredentialsButton;
    QPushButton* copyLoginButton;
    QPushButton* copyPasswordButton;
    QPushButton* logoutButton;
    QLabel* statusLabel;
    
    QVBoxLayout* mainLayout;
    QHBoxLayout* filterLayout;
    QHBoxLayout* buttonLayout;
    
    EncryptionManager *m_encryptionManager = nullptr;
    std::vector<Credential> allCredentials;
    std::vector<int> filteredIndices;
    int selectedRow;
    
    static const QString MASK_SYMBOL;
};
#endif 
