#include "Order.h"
#include "OrderException.h"

Order::Order(int id, int client_id, const QString& client_name, const QDate& event_date,
             const QString& event_type, const QString& address, int guest_count,
             const QString& status, const QVector<OrderLine>& lines, const QStringList& assigned_employees)
    : id_(id), client_id_(client_id), client_name_(client_name), event_date_(event_date),
      event_type_(event_type), address_(address), guest_count_(guest_count),
      status_(status), lines_(lines), assigned_employees_(assigned_employees) {
    if (guest_count < 1) throw OrderException("Количество гостей должно быть больше нуля");
}
int Order::id() const { return id_; }
int Order::client_id() const { return client_id_; }
QString Order::client_name() const { return client_name_; }
QDate Order::event_date() const { return event_date_; }
QString Order::event_type() const { return event_type_; }
QString Order::address() const { return address_; }
int Order::guest_count() const { return guest_count_; }
QString Order::status() const { return status_; }
QVector<OrderLine> Order::lines() const { return lines_; }
QStringList Order::assigned_employees() const { return assigned_employees_; }
double Order::total_cost() const { double result = 0; for (const auto& line : lines_) result += line.quantity * line.unit_price; return result; }
void Order::set_status(const QString& value) { status_ = value; }
void Order::set_details(const QString& client_name, const QDate& date, const QString& event_type,
                        const QString& address, int guests, const QVector<OrderLine>& lines,
                        const QStringList& employees, int client_id) {
    if (guests < 1) throw OrderException("Количество гостей должно быть больше нуля");
    client_name_ = client_name; event_date_ = date; event_type_ = event_type; address_ = address;
    guest_count_ = guests; lines_ = lines; assigned_employees_ = employees; client_id_ = client_id;
}
