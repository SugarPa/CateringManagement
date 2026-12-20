#pragma once
#include <QString>
#include <QStringList>
#include <QDate>
#include <QVector>

struct OrderLine {
    QString item_name;
    int quantity = 1;
    double unit_price = 0.0;
};

class Order {
private:
    int id_;
    int client_id_;
    QString client_name_;
    QDate event_date_;
    QString event_type_;
    QString address_;
    int guest_count_;
    QString status_;
    QVector<OrderLine> lines_;
    QStringList assigned_employees_;
public:
    Order(int id = 0, int client_id = 0, const QString& client_name = {},
          const QDate& event_date = QDate::currentDate(), const QString& event_type = {},
          const QString& address = {}, int guest_count = 1, const QString& status = "Новый",
          const QVector<OrderLine>& lines = {}, const QStringList& assigned_employees = {});
    int id() const;
    int client_id() const;
    QString client_name() const;
    QDate event_date() const;
    QString event_type() const;
    QString address() const;
    int guest_count() const;
    QString status() const;
    QVector<OrderLine> lines() const;
    QStringList assigned_employees() const;
    double total_cost() const;
    void set_status(const QString& value);
    void set_details(const QString& client_name, const QDate& date, const QString& event_type,
                     const QString& address, int guests, const QVector<OrderLine>& lines,
                     const QStringList& employees, int client_id);
};
