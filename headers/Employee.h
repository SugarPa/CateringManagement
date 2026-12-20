#pragma once

#include <QString>

class Employee {
private:
    int id_;
    QString full_name_;
    QString position_;
    QString phone_;

public:
    Employee(int id = 0, const QString& full_name = {}, const QString& position = {}, const QString& phone = {});
    int id() const;
    QString full_name() const;
    QString position() const;
    QString phone() const;
    void set_full_name(const QString& value);
    void set_position(const QString& value);
    void set_phone(const QString& value);
};
