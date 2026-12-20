#pragma once

#include <QString>
#include <QStringList>

class Service {
private:
    int id_;
    QString name_;
    QString description_;
    double price_;
    QStringList assigned_employees_;

public:
    Service(int id = 0, const QString& name = {}, const QString& description = {},
            double price = 0.0, const QStringList& assigned_employees = {});

    int id() const;
    QString name() const;
    QString description() const;
    double price() const;
    QStringList assigned_employees() const;
    void set_name(const QString& name);
    void set_description(const QString& description);
    void set_price(double price);
    void set_assigned_employees(const QStringList& employees);
};
