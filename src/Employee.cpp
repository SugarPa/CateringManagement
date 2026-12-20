#include "Employee.h"
#include "ValidationException.h"
#include <QRegularExpression>

static bool valid_belarus_phone_employee(const QString& phone) {
    return QRegularExpression(R"(^\+375 (25|29|33|44) \d{3}-\d{2}-\d{2}$)").match(phone.trimmed()).hasMatch();
}

Employee::Employee(int id, const QString& full_name, const QString& position, const QString& phone)
    : id_(id), full_name_(full_name), position_(position), phone_(phone) {
    if (!phone_.isEmpty() && !valid_belarus_phone_employee(phone_))
        throw ValidationException("Телефон должен быть в формате +375 33 123-45-67");
}
int Employee::id() const { return id_; }
QString Employee::full_name() const { return full_name_; }
QString Employee::position() const { return position_; }
QString Employee::phone() const { return phone_; }
void Employee::set_full_name(const QString& value) { full_name_ = value; }
void Employee::set_position(const QString& value) { position_ = value; }
void Employee::set_phone(const QString& value) {
    if (!valid_belarus_phone_employee(value))
        throw ValidationException("Телефон должен быть в формате +375 33 123-45-67");
    phone_ = value;
}
