#ifndef CREDENTIAL_H
#define CREDENTIAL_H
#include <QString>
#include <QByteArray>
struct Credential {
    QString url;
    QByteArray encryptedLogin;
    QByteArray encryptedPassword;
    
    Credential() = default;
    Credential(const QString& u, const QByteArray& login, const QByteArray& pass)
        : url(u), encryptedLogin(login), encryptedPassword(pass) {}
};
#endif 
