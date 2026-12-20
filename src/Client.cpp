#include "Client.h"
#include "ValidationException.h"
#include <QRegularExpression>

static bool valid_belarus_phone(const QString& phone) {
    return QRegularExpression(R"(^\+375 (25|29|33|44) \d{3}-\d{2}-\d{2}$)").match(phone.trimmed()).hasMatch();
}

Client::Client(int id, const QString& full_name, const QString& phone, const QString& email, const QString& login, const QString& password, const QString& address, const QString& document, const QString& authority_basis, const QString& organization, const QString& unp, const QString& okpo, const QString& bank_account, const QString& bank, const QString& bik)
    : id_(id), full_name_(full_name), phone_(phone), email_(email), login_(login), password_(password), address_(address), document_(document), authority_basis_(authority_basis), organization_(organization), unp_(unp), okpo_(okpo), bank_account_(bank_account), bank_(bank), bik_(bik) {
    if (!phone_.isEmpty() && !valid_belarus_phone(phone_))
        throw ValidationException("Телефон должен быть в формате +375 33 123-45-67");
}
int Client::id() const { return id_; }
QString Client::full_name() const { return full_name_; }
QString Client::phone() const { return phone_; }
QString Client::email() const { return email_; }
QString Client::login() const { return login_; }
QString Client::password() const { return password_; }
QString Client::address() const { return address_; }
QString Client::document() const { return document_; }
QString Client::authority_basis() const { return authority_basis_; }
QString Client::organization() const { return organization_; }
QString Client::unp() const { return unp_; }
QString Client::okpo() const { return okpo_; }
QString Client::bank_account() const { return bank_account_; }
QString Client::bank() const { return bank_; }
QString Client::bik() const { return bik_; }
void Client::set_full_name(const QString& value) { full_name_ = value; }
void Client::set_phone(const QString& value) {
    if (!valid_belarus_phone(value)) throw ValidationException("Телефон должен быть в формате +375 33 123-45-67");
    phone_ = value;
}
void Client::set_email(const QString& value) { email_ = value; }
void Client::set_credentials(const QString& login, const QString& password) { login_ = login; password_ = password; }
