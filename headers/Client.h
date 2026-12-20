#pragma once
#include <QString>

class Client {
private:
    int id_;
    QString full_name_;
    QString phone_;
    QString email_;
    QString login_;
    QString password_;
    QString address_;
    QString document_;
    QString authority_basis_;
    QString organization_;
    QString unp_;
    QString okpo_;
    QString bank_account_;
    QString bank_;
    QString bik_;
public:
    Client(int id = 0, const QString& full_name = {}, const QString& phone = {}, const QString& email = {}, const QString& login = {}, const QString& password = {}, const QString& address = {}, const QString& document = {}, const QString& authority_basis = {}, const QString& organization = {}, const QString& unp = {}, const QString& okpo = {}, const QString& bank_account = {}, const QString& bank = {}, const QString& bik = {});
    int id() const;
    QString full_name() const;
    QString phone() const;
    QString email() const;
    QString login() const;
    QString password() const;
    QString address() const;
    QString document() const;
    QString authority_basis() const;
    QString organization() const;
    QString unp() const;
    QString okpo() const;
    QString bank_account() const;
    QString bank() const;
    QString bik() const;
    void set_full_name(const QString& value);
    void set_phone(const QString& value);
    void set_email(const QString& value);
    void set_credentials(const QString& login, const QString& password);
};
