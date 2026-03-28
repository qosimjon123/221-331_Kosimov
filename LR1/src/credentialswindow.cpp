#include "credentialswindow.h"
#include "encryptionmanager.h"
#include "loginwindow.h"
#include <QApplication>
#include <QClipboard>
#include <QHeaderView>
#include <QMessageBox>
#include <QTimer>
#include <QItemSelectionModel>
const QString CredentialsWindow::MASK_SYMBOL = "•";
CredentialsWindow::CredentialsWindow(QWidget *parent)
    : QWidget(parent), selectedRow(-1) {
    setupUI();
    setupTable();
}
CredentialsWindow::~CredentialsWindow() {
}
void CredentialsWindow::setupUI() {
    setWindowTitle("Менеджер паролей - Учетные данные");
    setMinimumSize(800, 600);
    
    
    QLabel* filterLabel = new QLabel("Фильтр по названию сайта:");
    filterLabel->setStyleSheet("font-weight: bold;");
    
    filterEdit = new QLineEdit();
    filterEdit->setPlaceholderText("Введите название сайта для фильтрации...");
    filterEdit->setStyleSheet("padding: 5px; border: 1px solid #ccc; border-radius: 3px;");
    
    
    credentialsTable = new QTableWidget();
    credentialsTable->setColumnCount(3);
    credentialsTable->setHorizontalHeaderLabels({"URL", "Логин", "Пароль"});
    
    
    showCredentialsButton = new QPushButton("Показать учетные данные");
    showCredentialsButton->setStyleSheet("padding: 8px; background-color: #2196F3; color: white; border: none; border-radius: 3px;");
    showCredentialsButton->setEnabled(false);
    
    copyLoginButton = new QPushButton("Копировать логин");
    copyLoginButton->setStyleSheet("padding: 8px; background-color: #4CAF50; color: white; border: none; border-radius: 3px;");
    copyLoginButton->setEnabled(false);
    
    copyPasswordButton = new QPushButton("Копировать пароль");
    copyPasswordButton->setStyleSheet("padding: 8px; background-color: #FF9800; color: white; border: none; border-radius: 3px;");
    copyPasswordButton->setEnabled(false);
    
    logoutButton = new QPushButton("Выход");
    logoutButton->setStyleSheet("padding: 8px; background-color: #f44336; color: white; border: none; border-radius: 3px;");
    
    statusLabel = new QLabel();
    statusLabel->setStyleSheet("color: green; font-weight: bold;");
    
    
    filterLayout = new QHBoxLayout();
    filterLayout->addWidget(filterLabel);
    filterLayout->addWidget(filterEdit);
    
    buttonLayout = new QHBoxLayout();
    buttonLayout->addWidget(showCredentialsButton);
    buttonLayout->addWidget(copyLoginButton);
    buttonLayout->addWidget(copyPasswordButton);
    buttonLayout->addStretch();
    buttonLayout->addWidget(logoutButton);
    
    mainLayout = new QVBoxLayout();
    mainLayout->addLayout(filterLayout);
    mainLayout->addWidget(credentialsTable);
    mainLayout->addLayout(buttonLayout);
    mainLayout->addWidget(statusLabel);
    
    mainLayout->setSpacing(10);
    mainLayout->setContentsMargins(10, 10, 10, 10);
    
    setLayout(mainLayout);
    
    
    connect(filterEdit, &QLineEdit::textChanged, this, &CredentialsWindow::onFilterChanged);
    connect(credentialsTable, &QTableWidget::cellClicked, this, &CredentialsWindow::onRowSelected);
    connect(credentialsTable, &QTableWidget::currentCellChanged, this,
            &CredentialsWindow::onCurrentCellChanged);
    connect(credentialsTable->selectionModel(), &QItemSelectionModel::selectionChanged, this,
            &CredentialsWindow::onTableSelectionChanged);
    connect(showCredentialsButton, &QPushButton::clicked, this, &CredentialsWindow::onShowCredentialsClicked);
    connect(copyLoginButton, &QPushButton::clicked, this, &CredentialsWindow::onCopyLoginClicked);
    connect(copyPasswordButton, &QPushButton::clicked, this, &CredentialsWindow::onCopyPasswordClicked);
    connect(logoutButton, &QPushButton::clicked, this, &CredentialsWindow::onLogoutClicked);
}
void CredentialsWindow::setupTable() {
    
    credentialsTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    credentialsTable->setSelectionMode(QAbstractItemView::SingleSelection);
    credentialsTable->setAlternatingRowColors(true);
    credentialsTable->horizontalHeader()->setStretchLastSection(true);
    credentialsTable->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    credentialsTable->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
    credentialsTable->horizontalHeader()->setSectionResizeMode(2, QHeaderView::Stretch);
    credentialsTable->verticalHeader()->setVisible(false);
    credentialsTable->setWordWrap(false);
}
void CredentialsWindow::setEncryptionManager(EncryptionManager *manager)
{
    m_encryptionManager = manager;
}
void CredentialsWindow::setCredentials(const std::vector<Credential>& credentials) {
    allCredentials = credentials;
    populateTable(credentials);
}
void CredentialsWindow::secureCleanup()
{
    allCredentials.clear();
    filteredIndices.clear();
}
void CredentialsWindow::clearTable() {
    credentialsTable->setRowCount(0);
    filteredIndices.clear();
    selectedRow = -1;
    updateButtonsState();
}
void CredentialsWindow::populateTable(const std::vector<Credential>& credentials) {
    clearTable();
    
    credentialsTable->setRowCount(static_cast<int>(credentials.size()));
    filteredIndices.clear();
    const QString maskedField = QString(10, QChar(0x2022));
    for (size_t i = 0; i < credentials.size(); ++i) {
        const auto& cred = credentials[i];
        const int row = static_cast<int>(i);
        
        QTableWidgetItem* urlItem = new QTableWidgetItem(cred.url);
        urlItem->setFlags(urlItem->flags() & ~Qt::ItemIsEditable);
        credentialsTable->setItem(row, 0, urlItem);
        
        QTableWidgetItem* loginItem = new QTableWidgetItem(maskedField);
        loginItem->setFlags(loginItem->flags() & ~Qt::ItemIsEditable);
        credentialsTable->setItem(row, 1, loginItem);
        QTableWidgetItem* passwordItem = new QTableWidgetItem(maskedField);
        passwordItem->setFlags(passwordItem->flags() & ~Qt::ItemIsEditable);
        credentialsTable->setItem(row, 2, passwordItem);
        filteredIndices.push_back(row);
    }
    
    credentialsTable->resizeRowsToContents();
    selectFirstRowIfAny();
}
void CredentialsWindow::filterTable(const QString& filterText) {
    if (filterText.isEmpty()) {
        populateTable(allCredentials);
        return;
    }
    
    clearTable();
    filteredIndices.clear();
    
    QString lowerFilter = filterText.toLower();
    
    for (size_t i = 0; i < allCredentials.size(); ++i) {
        const auto& cred = allCredentials[i];
        
        if (cred.url.toLower().contains(lowerFilter)) {
            const int row = credentialsTable->rowCount();
            credentialsTable->insertRow(row);
            const QString maskedField = QString(10, QChar(0x2022));
            QTableWidgetItem* urlItem = new QTableWidgetItem(cred.url);
            urlItem->setFlags(urlItem->flags() & ~Qt::ItemIsEditable);
            credentialsTable->setItem(row, 0, urlItem);
            QTableWidgetItem* loginItem = new QTableWidgetItem(maskedField);
            loginItem->setFlags(loginItem->flags() & ~Qt::ItemIsEditable);
            credentialsTable->setItem(row, 1, loginItem);
            QTableWidgetItem* passwordItem = new QTableWidgetItem(maskedField);
            passwordItem->setFlags(passwordItem->flags() & ~Qt::ItemIsEditable);
            credentialsTable->setItem(row, 2, passwordItem);
            filteredIndices.push_back(static_cast<int>(i));
        }
    }
    
    credentialsTable->resizeRowsToContents();
    selectFirstRowIfAny();
}
void CredentialsWindow::selectFirstRowIfAny()
{
    if (credentialsTable->rowCount() <= 0) {
        selectedRow = -1;
        updateButtonsState();
        return;
    }
    credentialsTable->setCurrentCell(0, 0);
    credentialsTable->selectRow(0);
    selectedRow = 0;
    updateButtonsState();
}
void CredentialsWindow::onTableSelectionChanged()
{
    const int r = credentialsTable->currentRow();
    if (r >= 0) {
        selectedRow = r;
        updateButtonsState();
    }
}
int CredentialsWindow::visibleRowForAction() const
{
    int r = credentialsTable->currentRow();
    if (r >= 0) {
        return r;
    }
    if (selectedRow >= 0) {
        return selectedRow;
    }
    const QList<QTableWidgetItem *> sel = credentialsTable->selectedItems();
    if (!sel.isEmpty()) {
        return sel.first()->row();
    }
    return -1;
}
QString CredentialsWindow::maskData(const QString& data) {
    if (data.isEmpty()) {
        return "";
    }
    
    QString masked;
    for (int i = 0; i < qMin(data.length(), 12); ++i) {
        masked += MASK_SYMBOL;
    }
    
    return masked;
}
int CredentialsWindow::getOriginalRow(int visibleRow) {
    if (visibleRow >= 0 && visibleRow < static_cast<int>(filteredIndices.size())) {
        return filteredIndices[visibleRow];
    }
    return -1;
}
void CredentialsWindow::updateButtonsState() {
    bool hasSelection = selectedRow >= 0;
    showCredentialsButton->setEnabled(hasSelection);
    copyLoginButton->setEnabled(hasSelection);
    copyPasswordButton->setEnabled(hasSelection);
}
void CredentialsWindow::onFilterChanged() {
    filterTable(filterEdit->text());
}
void CredentialsWindow::onRowSelected(int row, int column) {
    Q_UNUSED(column);
    if (row >= 0) {
        selectedRow = row;
        updateButtonsState();
    }
}
void CredentialsWindow::onCurrentCellChanged(int currentRow, int currentColumn, int previousRow,
                                            int previousColumn)
{
    Q_UNUSED(currentColumn);
    Q_UNUSED(previousRow);
    Q_UNUSED(previousColumn);
    selectedRow = currentRow;
    updateButtonsState();
}
void CredentialsWindow::onShowCredentialsClicked() {
    if (!m_encryptionManager) {
        QMessageBox::warning(this, QStringLiteral("Ошибка"),
                             QStringLiteral("Модуль шифрования не инициализирован."));
        return;
    }
    const int vis = visibleRowForAction();
    if (vis < 0) {
        QMessageBox::information(this, QStringLiteral("Выбор"),
                                 QStringLiteral("Выберите строку в таблице."));
        return;
    }
    const int originalRow = getOriginalRow(vis);
    if (originalRow < 0) {
        return;
    }
    LoginWindow unlockDialog(nullptr);
    const QString pin = unlockDialog.showUnlockDialog();
    if (pin.isEmpty()) {
        return;
    }
    const Credential &cred = allCredentials[static_cast<size_t>(originalRow)];
    const QByteArray loginBytes = m_encryptionManager->decryptData(cred.encryptedLogin, pin);
    const QByteArray passBytes = m_encryptionManager->decryptData(cred.encryptedPassword, pin);
    if (loginBytes.isEmpty() || passBytes.isEmpty()) {
        QMessageBox::warning(this, QStringLiteral("Ошибка"),
                             QStringLiteral("Неверный PIN или повреждённые данные записи."));
        return;
    }
    const QString login = QString::fromUtf8(loginBytes);
    const QString password = QString::fromUtf8(passBytes);
    QMessageBox::information(
        this, QStringLiteral("Учётные данные"),
        QStringLiteral("URL: %1\nЛогин: %2\nПароль: %3")
            .arg(cred.url)
            .arg(login)
            .arg(password));
    statusLabel->setText(QStringLiteral("Данные показаны"));
}
void CredentialsWindow::onCopyLoginClicked() {
    if (!m_encryptionManager) {
        return;
    }
    const int vis = visibleRowForAction();
    if (vis < 0) {
        QMessageBox::information(this, QStringLiteral("Выбор"),
                                 QStringLiteral("Выберите строку в таблице."));
        return;
    }
    const int originalRow = getOriginalRow(vis);
    if (originalRow < 0) {
        return;
    }
    LoginWindow unlockDialog(nullptr);
    const QString pin = unlockDialog.showUnlockDialog();
    if (pin.isEmpty()) {
        return;
    }
    const Credential &cred = allCredentials[static_cast<size_t>(originalRow)];
    const QByteArray loginBytes = m_encryptionManager->decryptData(cred.encryptedLogin, pin);
    if (loginBytes.isEmpty()) {
        QMessageBox::warning(this, QStringLiteral("Ошибка"),
                             QStringLiteral("Неверный PIN или повреждённые данные."));
        return;
    }
    const QString login = QString::fromUtf8(loginBytes);
    if (QClipboard *clipboard = QApplication::clipboard()) {
        clipboard->setText(login);
        statusLabel->setText(QStringLiteral("Логин скопирован в буфер обмена"));
        QTimer::singleShot(30000, QApplication::instance(), []() {
            if (QClipboard *cb = QApplication::clipboard()) {
                cb->clear();
            }
        });
    }
}
void CredentialsWindow::onCopyPasswordClicked() {
    if (!m_encryptionManager) {
        return;
    }
    const int vis = visibleRowForAction();
    if (vis < 0) {
        QMessageBox::information(this, QStringLiteral("Выбор"),
                                 QStringLiteral("Выберите строку в таблице."));
        return;
    }
    const int originalRow = getOriginalRow(vis);
    if (originalRow < 0) {
        return;
    }
    LoginWindow unlockDialog(nullptr);
    const QString pin = unlockDialog.showUnlockDialog();
    if (pin.isEmpty()) {
        return;
    }
    const Credential &cred = allCredentials[static_cast<size_t>(originalRow)];
    const QByteArray passBytes = m_encryptionManager->decryptData(cred.encryptedPassword, pin);
    if (passBytes.isEmpty()) {
        QMessageBox::warning(this, QStringLiteral("Ошибка"),
                             QStringLiteral("Неверный PIN или повреждённые данные."));
        return;
    }
    const QString password = QString::fromUtf8(passBytes);
    if (QClipboard *clipboard = QApplication::clipboard()) {
        clipboard->setText(password);
        statusLabel->setText(QStringLiteral("Пароль скопирован в буфер обмена"));
        QTimer::singleShot(30000, QApplication::instance(), []() {
            if (QClipboard *cb = QApplication::clipboard()) {
                cb->clear();
            }
        });
    }
}
void CredentialsWindow::onLogoutClicked() {
    emit logoutRequested();
}
