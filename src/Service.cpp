#include "Service.h"

Service::Service(int id, const QString& name, const QString& description,
                 double price, const QStringList& assigned_employees)
    : id_(id), name_(name), description_(description), price_(price),
      assigned_employees_(assigned_employees) {}

int Service::id() const { return id_; }
QString Service::name() const { return name_; }
QString Service::description() const { return description_; }
double Service::price() const { return price_; }
QStringList Service::assigned_employees() const { return assigned_employees_; }
void Service::set_name(const QString& name) { name_ = name; }
void Service::set_description(const QString& description) { description_ = description; }
void Service::set_price(double price) { price_ = price; }
void Service::set_assigned_employees(const QStringList& employees) { assigned_employees_ = employees; }
