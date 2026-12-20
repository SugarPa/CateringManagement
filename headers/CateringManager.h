#pragma once

#include "Service.h"
#include "Food.h"
#include "Client.h"
#include "Employee.h"
#include "Order.h"
#include <QVector>
#include <QString>
#include <memory>

class CateringManager {
private:
    QVector<Service> services_;
    QVector<std::shared_ptr<Food>> foods_;
    QVector<Client> clients_;
    QVector<Employee> employees_;
    QVector<Order> orders_;
    int next_order_id_;

public:
    CateringManager();
    const QVector<Service>& services() const;
    const QVector<std::shared_ptr<Food>>& foods() const;
    const QVector<Client>& clients() const;
    const QVector<Employee>& employees() const;
    const QVector<Order>& orders() const;

    void add_service(const Service& value);
    void add_food(const std::shared_ptr<Food>& value);
    void add_client(const Client& value);
    void add_employee(const Employee& value);
    void remove_client(int id);
    void remove_employee(int id);
    void add_order(const Order& value);
    void update_order_status(int id, const QString& status);
    void remove_order(int id);
    void update_order(const Order& value);

    void save(const QString& file_name) const;
    void load(const QString& file_name);
    void seed_demo_data();
};
