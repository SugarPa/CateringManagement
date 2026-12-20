#pragma once
#include "CateringManager.h"
#include <QMainWindow>
#include <QTableWidget>
#include <QLabel>
#include <QLineEdit>

enum class UserRole { Owner, Client };

class MainWindow : public QMainWindow {
    Q_OBJECT
private:
    CateringManager manager_;
    QString data_file_;
    UserRole role_;
    int current_client_id_;
    bool authenticated_;
    QTableWidget* orders_table_;
    QTableWidget* services_table_;
    QTableWidget* dishes_table_;
    QTableWidget* clients_table_;
    QTableWidget* employees_table_;
    QLabel* summary_label_;
    QLineEdit* dishes_search_;
    void choose_role();
    void build_ui();
    QWidget* create_dashboard();
    QWidget* create_orders_page();
    QWidget* create_catalog_page(QTableWidget*& table, const QStringList& headers);
    QWidget* create_people_page(QTableWidget*& table, const QStringList& headers);
    void refresh_all();
    void refresh_orders();
    void refresh_catalogs();
    void refresh_people();
    void save_data();
    void create_contract(int order_id);
private slots:
    void add_order();
    void delete_order();
    void edit_order();
    void add_client();
    void add_service();
    void add_dish();
    void add_employee();
    void delete_client();
    void delete_employee();
public:
    explicit MainWindow(QWidget* parent = nullptr);
    ~MainWindow() override;
};
