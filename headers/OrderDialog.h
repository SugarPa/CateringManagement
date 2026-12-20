#pragma once
#include "CateringManager.h"
#include <QDialog>
#include <QComboBox>
#include <QSpinBox>
#include <QLineEdit>
#include <QLabel>
#include <QTableWidget>

class OrderDialog : public QDialog {
    Q_OBJECT
private:
    CateringManager& manager_;
    int fixed_client_id_;
    const Order* existing_order_;
    QComboBox* client_combo_;
    QComboBox* event_combo_;
    QLineEdit* date_edit_;
    QLineEdit* address_edit_;
    QSpinBox* guest_spin_;
    QLineEdit* search_edit_;
    QLineEdit* service_search_edit_;
    QTableWidget* dish_table_;
    QTableWidget* service_table_;
    QLabel* total_label_;
    QStringList assigned_employees() const;
    double calculate_total() const;
private slots:
    void update_total();
    void filter_food(const QString& text);
    void filter_services(const QString& text);
public:
    explicit OrderDialog(CateringManager& manager, QWidget* parent = nullptr,
                         int fixed_client_id = 0, const Order* existing_order = nullptr);
    Order create_order(int id) const;
};
