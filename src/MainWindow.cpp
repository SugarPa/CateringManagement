#include "MainWindow.h"
#include "OrderDialog.h"
#include "CateringException.h"
#include "ValidationException.h"
#include "Appetizer.h"
#include "HotDish.h"
#include "Dessert.h"
#include "Drink.h"
#include "Salad.h"
#include "Bakery.h"
#include "SideDish.h"
#include <QTabWidget>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFormLayout>
#include <QPushButton>
#include <QHeaderView>
#include <QMessageBox>
#include <QCheckBox>
#include <QEvent>
#include <QInputDialog>
#include <QMenu>
#include <QStatusBar>
#include <QComboBox>
#include <QDialogButtonBox>
#include <QLineEdit>
#include <QDoubleSpinBox>
#include <QAbstractSpinBox>
#include <QRegularExpression>
#include <QDialog>
#include <QCryptographicHash>
#include <QStandardPaths>
#include <QDir>
#include <QPdfWriter>
#include <QTextDocument>
#include <QDateTime>
#include <QTimer>
#include <QCoreApplication>
#include <QApplication>
#include <QFileInfo>
#include <QPageSize>
#include <QMap>
#include <QListWidget>
#include <QScrollArea>
#include <QSet>
#include <QLocale>


class RussianMessageBoxButtons final : public QObject {
public:
    using QObject::QObject;

protected:
    bool eventFilter(QObject* watched, QEvent* event) override {
        if (event->type() == QEvent::Show) {
            if (auto* message = qobject_cast<QMessageBox*>(watched)) {
                const QList<QPair<QMessageBox::StandardButton, QString>> captions{
                    {QMessageBox::Ok, "ОК"},
                    {QMessageBox::Yes, "Да"},
                    {QMessageBox::No, "Нет"},
                    {QMessageBox::Cancel, "Отмена"},
                    {QMessageBox::Close, "Закрыть"},
                    {QMessageBox::Save, "Сохранить"},
                    {QMessageBox::Discard, "Не сохранять"},
                    {QMessageBox::Apply, "Применить"},
                    {QMessageBox::Reset, "Сбросить"},
                    {QMessageBox::Retry, "Повторить"},
                    {QMessageBox::Ignore, "Пропустить"},
                    {QMessageBox::Abort, "Прервать"},
                    {QMessageBox::Help, "Справка"}
                };
                for (const auto& caption : captions) {
                    if (auto* button = message->button(caption.first))
                        button->setText(caption.second);
                }
            }
        }
        return QObject::eventFilter(watched, event);
    }
};

static QString password_hash(const QString& value) {
    return QString::fromLatin1(QCryptographicHash::hash(value.toUtf8(), QCryptographicHash::Sha256).toHex());
}

static bool ask_form(QWidget* parent, const QString& title, const QStringList& labels,
                     QStringList& values, const QStringList& defaults = {}) {
    QDialog dialog(parent); dialog.setWindowTitle(title); dialog.resize(520, 120 + labels.size() * 54);
    auto* layout = new QVBoxLayout(&dialog); auto* form = new QFormLayout;
    form->setLabelAlignment(Qt::AlignRight | Qt::AlignVCenter);
    form->setFormAlignment(Qt::AlignHCenter | Qt::AlignTop);
    form->setFieldGrowthPolicy(QFormLayout::FieldsStayAtSizeHint);
    QList<QLineEdit*> edits;
    for (int i=0;i<labels.size();++i) {
        auto* edit=new QLineEdit; edit->setMinimumWidth(260); edit->setMaximumWidth(340); edit->setAlignment(Qt::AlignCenter);
        if(i<defaults.size()) edit->setText(defaults[i]);
        if(labels[i].contains("Пароль")) edit->setEchoMode(QLineEdit::Password);
        if(labels[i].contains("Телефон")) edit->setPlaceholderText("+375 33 123-45-67");
        form->addRow(labels[i],edit); edits<<edit;
    }
    layout->addLayout(form);
    auto* buttons=new QDialogButtonBox(QDialogButtonBox::Save|QDialogButtonBox::Cancel);
    buttons->button(QDialogButtonBox::Save)->setText("Сохранить"); buttons->button(QDialogButtonBox::Cancel)->setText("Отмена");
    QObject::connect(buttons,&QDialogButtonBox::accepted,&dialog,[&]() {
        for (int i=0;i<labels.size();++i) {
            const QString value=edits[i]->text().trimmed();
            QString error;
            if (labels[i].contains("Телефон") && !value.isEmpty() && !QRegularExpression(R"(^\+375 (25|29|33|44) \d{3}-\d{2}-\d{2}$)").match(value).hasMatch()) error="Телефон должен быть в формате +375 33 123-45-67.";
            else if (labels[i].contains("Электронная почта") && !value.isEmpty() && !QRegularExpression(R"(^[^\s@]+@[^\s@]+\.[^\s@]+$)").match(value).hasMatch()) error="Введите корректный адрес электронной почты.";
            else if (labels[i].contains("ФИО") && value.split(QRegularExpression("\\s+"),Qt::SkipEmptyParts).size()<3) error="Введите фамилию, имя и отчество.";
            else if ((labels[i].contains("Логин") || labels[i].contains("Пароль")) && value.isEmpty()) error="Это поле обязательно для заполнения.";
            if (!error.isEmpty()) { QMessageBox::warning(&dialog,"Проверьте ввод",error); edits[i]->setFocus(); edits[i]->selectAll(); return; }
        }
        dialog.accept();
    });
    QObject::connect(buttons,&QDialogButtonBox::rejected,&dialog,&QDialog::reject); layout->addWidget(buttons);
    if(dialog.exec()!=QDialog::Accepted) return false; values.clear(); for(auto* e:edits) values<<e->text().trimmed(); return true;
}

static bool has_full_name(const QString& value) {
    return value.trimmed().split(QRegularExpression("\\s+"), Qt::SkipEmptyParts).size() >= 3;
}

MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent), data_file_(QDir(QCoreApplication::applicationDirPath()).filePath("catering_data.json")),
      role_(UserRole::Owner), current_client_id_(0), authenticated_(false), orders_table_(nullptr), services_table_(nullptr),
      dishes_table_(nullptr), clients_table_(nullptr), employees_table_(nullptr), summary_label_(nullptr), dishes_search_(nullptr) {
    qApp->installEventFilter(new RussianMessageBoxButtons(qApp));
    resize(1240, 800);
    try { manager_.load(data_file_); } catch (const std::exception& error) { QMessageBox::warning(this,"Загрузка данных",error.what()); manager_.seed_demo_data(); }
    choose_role();
    if (!authenticated_) { hide(); QTimer::singleShot(0, qApp, &QCoreApplication::quit); return; }
    build_ui(); refresh_all();
}
MainWindow::~MainWindow() { try { save_data(); } catch (...) {} }

void MainWindow::choose_role() {
    while (!authenticated_) {
        QDialog dialog(this);
        dialog.setWindowTitle("Вход в CateringBY");
        dialog.setModal(true);
        dialog.resize(420, 190);
        auto* layout = new QVBoxLayout(&dialog);
        auto* form = new QFormLayout;
        auto* login = new QLineEdit; login->setAlignment(Qt::AlignCenter); login->setMinimumWidth(260);
        auto* password = new QLineEdit; password->setAlignment(Qt::AlignCenter); password->setMinimumWidth(260);
        password->setEchoMode(QLineEdit::Password);
        login->setPlaceholderText("Введите логин");
        password->setPlaceholderText("Введите пароль");
        form->addRow("Логин:", login);
        form->addRow("Пароль:", password);
        layout->addLayout(form);

        auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
        buttons->button(QDialogButtonBox::Ok)->setText("Войти");
        buttons->button(QDialogButtonBox::Cancel)->setText("Выход");
        auto* register_button = new QPushButton("Регистрация клиента");
        layout->addWidget(register_button);
        layout->addWidget(buttons);

        connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
        connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
        connect(register_button, &QPushButton::clicked, &dialog, [&]() {
            QStringList v;
            if (!ask_form(&dialog, "Регистрация клиента",
                          {"ФИО:", "Телефон (+375 33 123-45-67):", "Электронная почта:", "Адрес:", "Документ:", "Основание полномочий:", "Наименование организации:", "УНП:", "ОКПО:", "Расчётный счёт:", "Банк:", "БИК:", "Логин:", "Пароль:"}, v))
                return;
            if (v.size() != 14 || v[0].isEmpty() || v[12].isEmpty() || v[13].isEmpty()) {
                QMessageBox::warning(&dialog, "Регистрация", "Укажите полное ФИО, логин и пароль.");
                return;
            }
            try {
                int id = 1;
                for (const auto& client : manager_.clients()) {
                    id = qMax(id, client.id() + 1);
                    if (client.login().compare(v[12], Qt::CaseInsensitive) == 0)
                        throw ValidationException("Такой логин уже используется.");
                }
                manager_.add_client(Client(id, v[0], v[1], v[2], v[12], password_hash(v[13]),
                    v[3], v[4], v[5], v[6], v[7], v[8], v[9], v[10], v[11]));
                current_client_id_ = id;
                role_ = UserRole::Client;
                manager_.save(data_file_);
                authenticated_ = true;
                dialog.accept();
            } catch (const std::exception& e) {
                QMessageBox::warning(&dialog, "Ошибка регистрации", e.what());
            }
        });

        if (dialog.exec() != QDialog::Accepted)
            break;
        if (authenticated_)
            break;

        const QString entered_login = login->text().trimmed();
        const QString entered_password = password->text();
        if (entered_login.isEmpty() || entered_password.isEmpty()) {
            QMessageBox::warning(this, "Вход", "Введите логин и пароль.");
            continue;
        }

        if (entered_login.compare("admin", Qt::CaseInsensitive) == 0 &&
            entered_password == "catering2026") {
            role_ = UserRole::Owner;
            current_client_id_ = 0;
            authenticated_ = true;
            break;
        }

        bool found = false;
        for (const auto& client : manager_.clients()) {
            if (client.login().compare(entered_login, Qt::CaseInsensitive) == 0 &&
                client.password() == password_hash(entered_password)) {
                current_client_id_ = client.id();
                role_ = UserRole::Client;
                authenticated_ = true;
                found = true;
                break;
            }
        }
        if (!found)
            QMessageBox::warning(this, "Ошибка входа",
                                 "Неверный логин или пароль. Проверьте введённые данные и попробуйте ещё раз.");
    }
}

void MainWindow::build_ui() {
    auto* central=new QWidget; auto* root=new QVBoxLayout(central); auto* header=new QHBoxLayout;
    auto* brand=new QLabel("CateringBY"); brand->setStyleSheet("font-size:25px;font-weight:800;color:#176b55;");
    auto* subtitle=new QLabel(role_==UserRole::Owner?"Управление кейтерингом":"Личный кабинет клиента"); subtitle->setStyleSheet("color:#667085;");
    header->addWidget(brand); header->addSpacing(14); header->addWidget(subtitle); header->addStretch();
    auto* role_label=new QLabel(role_==UserRole::Owner?"Владелец":"Клиент"); role_label->setStyleSheet("font-weight:600;padding:7px 12px;background:#eef7f3;border-radius:6px;"); header->addWidget(role_label);
    auto* save_button=new QPushButton("Сохранить данные"); save_button->setVisible(role_==UserRole::Owner); connect(save_button,&QPushButton::clicked,this,[this]{save_data();}); header->addWidget(save_button); root->addLayout(header);
    auto* tabs=new QTabWidget; tabs->addTab(create_dashboard(),"Обзор"); tabs->addTab(create_orders_page(),"Заказы");
    tabs->addTab(create_catalog_page(services_table_,{"ID","Услуга","Описание","Цена"}),"Услуги");
    tabs->addTab(create_catalog_page(dishes_table_,{"ID","Блюдо","Категория","Цена"}),"Меню");
    if(role_==UserRole::Owner){ tabs->addTab(create_people_page(clients_table_,{"ID","ФИО клиента","Телефон","Электронная почта","Логин","Действия"}),"Клиенты"); tabs->addTab(create_people_page(employees_table_,{"ID","ФИО сотрудника","Должность","Телефон","Действия"}),"Сотрудники"); }
    root->addWidget(tabs); setCentralWidget(central); setWindowTitle("CateringBY"); statusBar()->showMessage("Готово к работе");
}
QWidget* MainWindow::create_dashboard(){ auto* page=new QWidget; auto* l=new QVBoxLayout(page); auto* title=new QLabel(role_==UserRole::Owner?"Панель владельца":"Мои заказы"); title->setStyleSheet("font-size:22px;font-weight:700;"); l->addWidget(title); summary_label_=new QLabel; summary_label_->setWordWrap(true); summary_label_->setStyleSheet("font-size:16px;padding:20px;background:#eef7f3;border-radius:10px;"); l->addWidget(summary_label_); l->addStretch(); return page; }
QWidget* MainWindow::create_orders_page(){
    auto* page=new QWidget; auto* layout=new QVBoxLayout(page); auto* toolbar=new QHBoxLayout;
    auto* add=new QPushButton("＋ Новый заказ");
    connect(add,&QPushButton::clicked,this,&MainWindow::add_order);
    toolbar->addWidget(add); toolbar->addStretch(); layout->addLayout(toolbar);
    orders_table_=new QTableWidget; orders_table_->setColumnCount(11);
    orders_table_->setHorizontalHeaderLabels({"№","Клиент","Мероприятие","Дата","Гостей","Адрес","Статус","Цена, BYN","Персонал","Действия с заказом","Договор"});
    orders_table_->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents); orders_table_->horizontalHeader()->setStretchLastSection(false); orders_table_->setColumnWidth(8, 220); orders_table_->setColumnWidth(9, 170); orders_table_->setColumnWidth(10, 180); orders_table_->verticalHeader()->setDefaultSectionSize(42); orders_table_->setSelectionBehavior(QAbstractItemView::SelectRows); orders_table_->setEditTriggers(QAbstractItemView::NoEditTriggers); layout->addWidget(orders_table_); return page;
}
QWidget* MainWindow::create_catalog_page(QTableWidget*& table,const QStringList& headers){ auto* page=new QWidget; auto* layout=new QVBoxLayout(page);
    if(headers[1]=="Блюдо"){ dishes_search_=new QLineEdit; dishes_search_->setPlaceholderText("Поиск блюда по названию или категории..."); layout->addWidget(dishes_search_); connect(dishes_search_,&QLineEdit::textChanged,this,[this](const QString& text){for(int i=0;i<dishes_table_->rowCount();++i){QString t=dishes_table_->item(i,1)->text()+" "+dishes_table_->item(i,2)->text(); dishes_table_->setRowHidden(i,!t.contains(text,Qt::CaseInsensitive));}}); }
    if(role_==UserRole::Owner){ auto* b=new QPushButton(headers[1]=="Услуга"?"Добавить услугу":"Добавить блюдо"); connect(b,&QPushButton::clicked,this,headers[1]=="Услуга"?&MainWindow::add_service:&MainWindow::add_dish); layout->addWidget(b,0,Qt::AlignLeft); }
    table=new QTableWidget; table->setColumnCount(headers.size()); table->setHorizontalHeaderLabels(headers); table->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch); table->setEditTriggers(QAbstractItemView::NoEditTriggers); layout->addWidget(table); return page; }
QWidget* MainWindow::create_people_page(QTableWidget*& table,const QStringList& headers){ auto* page=new QWidget; auto* layout=new QVBoxLayout(page); auto* b=new QPushButton(headers[1]=="ФИО клиента"?"Добавить клиента":"Добавить сотрудника"); connect(b,&QPushButton::clicked,this,headers[1]=="ФИО клиента"?&MainWindow::add_client:&MainWindow::add_employee); layout->addWidget(b,0,Qt::AlignLeft); table=new QTableWidget; table->setColumnCount(headers.size()); table->setHorizontalHeaderLabels(headers); table->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch); table->setEditTriggers(QAbstractItemView::NoEditTriggers); layout->addWidget(table); return page; }

void MainWindow::refresh_all(){ refresh_orders(); refresh_catalogs(); if(role_==UserRole::Owner) refresh_people(); double sum=0; int count=0; for(const auto& o:manager_.orders()) if(role_==UserRole::Owner||o.client_id()==current_client_id_){sum+=o.total_cost();++count;} summary_label_->setText(role_==UserRole::Owner?QString("Заказов: %1     Клиентов: %2     Услуг: %3     Блюд: %4\nОбщая сумма заказов: %5 BYN").arg(manager_.orders().size()).arg(manager_.clients().size()).arg(manager_.services().size()).arg(manager_.foods().size()).arg(sum,0,'f',2):QString("Мои заказы: %1\nОбщая сумма: %2 BYN\nБлюд в меню: %3").arg(count).arg(sum,0,'f',2).arg(manager_.foods().size())); }
void MainWindow::refresh_orders() {
    QVector<const Order*> visible;
    for (const auto& order : manager_.orders())
        if (role_ == UserRole::Owner || order.client_id() == current_client_id_)
            visible << &order;

    orders_table_->setRowCount(visible.size());
    const QStringList statuses{"Новый", "Подтверждён", "В работе", "Выполнен", "Отменён"};
    for (int row = 0; row < visible.size(); ++row) {
        const Order& order = *visible[row];
        const QStringList cells{
            QString::number(order.id()), order.client_name(), order.event_type(),
            order.event_date().toString("dd.MM.yyyy"), QString::number(order.guest_count()),
            order.address(), order.status(), QString::number(order.total_cost(), 'f', 2) + " BYN",
            QString()
        };
        for (int col = 0; col < cells.size(); ++col)
            orders_table_->setItem(row, col, new QTableWidgetItem(cells[col]));
        auto* staff_button = new QPushButton("Показать список");
        const QStringList staff_list = order.assigned_employees();
        connect(staff_button, &QPushButton::clicked, this, [this, staff_list]() {
            QDialog dialog(this);
            dialog.setWindowTitle("Персонал заказа");
            dialog.resize(460, 360);
            auto* layout = new QVBoxLayout(&dialog);
            auto* list = new QListWidget(&dialog);
            list->setAlternatingRowColors(true);
            if (staff_list.isEmpty()) list->addItem("Персонал пока не назначен");
            else for (const QString& person : staff_list) list->addItem(person);
            layout->addWidget(list);
            auto* close = new QPushButton("Закрыть", &dialog);
            connect(close, &QPushButton::clicked, &dialog, &QDialog::accept);
            layout->addWidget(close);
            dialog.exec();
        });
        orders_table_->setCellWidget(row, 8, staff_button);

        if (role_ == UserRole::Owner) {
            auto* status = new QComboBox;
            status->addItems(statuses);
            status->setCurrentText(order.status());
            status->setProperty("order_id", order.id());
            connect(status, &QComboBox::currentTextChanged, this, [this, status](const QString& value) {
                if (value.isEmpty()) return;
                try {
                    manager_.update_order_status(status->property("order_id").toInt(), value);
                    save_data();
                    statusBar()->showMessage("Статус заказа обновлён", 2500);
                    refresh_all();
                } catch (const std::exception& e) {
                    QMessageBox::warning(this, "Изменение статуса", e.what());
                    refresh_orders();
                }
            });
            orders_table_->setCellWidget(row, 6, status);
        }

        auto* actions = new QPushButton("Действия с заказом");
        auto* menu = new QMenu(actions);
        QAction* edit_action = menu->addAction("Изменить заказ");
        QAction* delete_action = menu->addAction("Удалить заказ");
        actions->setMenu(menu);
        const int id = order.id();
        connect(edit_action, &QAction::triggered, this, [this, id]() {
            for (int r = 0; r < orders_table_->rowCount(); ++r)
                if (orders_table_->item(r, 0)->text().toInt() == id) { orders_table_->selectRow(r); break; }
            edit_order();
        });
        connect(delete_action, &QAction::triggered, this, [this, id]() {
            for (int r = 0; r < orders_table_->rowCount(); ++r)
                if (orders_table_->item(r, 0)->text().toInt() == id) { orders_table_->selectRow(r); break; }
            delete_order();
        });
        orders_table_->setCellWidget(row, 9, actions);

        auto* contract = new QPushButton("Сформировать договор");
        connect(contract, &QPushButton::clicked, this, [this, id]() { create_contract(id); });
        orders_table_->setCellWidget(row, 10, contract);
    }
}

void MainWindow::refresh_catalogs(){ services_table_->setRowCount(manager_.services().size()); for(int i=0;i<manager_.services().size();++i){const auto& v=manager_.services()[i]; QStringList c{QString::number(v.id()),v.name(),v.description(),QString::number(v.price(),'f',2)+" BYN"};for(int j=0;j<c.size();++j)services_table_->setItem(i,j,new QTableWidgetItem(c[j]));}
    dishes_table_->setRowCount(manager_.foods().size()); for(int i=0;i<manager_.foods().size();++i){const auto& v=manager_.foods()[i];QStringList c{QString::number(v->id()),v->name(),v->category(),QString::number(v->price(),'f',2)+" BYN"};for(int j=0;j<c.size();++j)dishes_table_->setItem(i,j,new QTableWidgetItem(c[j]));} }
void MainWindow::refresh_people() {
    clients_table_->setRowCount(manager_.clients().size());
    for (int i = 0; i < manager_.clients().size(); ++i) {
        const auto& client = manager_.clients()[i];
        QStringList values{QString::number(client.id()), client.full_name(), client.phone(),
                           client.email(), client.login()};
        for (int j = 0; j < values.size(); ++j)
            clients_table_->setItem(i, j, new QTableWidgetItem(values[j]));
        auto* remove = new QPushButton("Удалить");
        remove->setProperty("record_id", client.id());
        connect(remove, &QPushButton::clicked, this, &MainWindow::delete_client);
        clients_table_->setCellWidget(i, 5, remove);
    }

    employees_table_->setRowCount(manager_.employees().size());
    for (int i = 0; i < manager_.employees().size(); ++i) {
        const auto& employee = manager_.employees()[i];
        QStringList values{QString::number(employee.id()), employee.full_name(),
                           employee.position(), employee.phone()};
        for (int j = 0; j < values.size(); ++j)
            employees_table_->setItem(i, j, new QTableWidgetItem(values[j]));
        auto* remove = new QPushButton("Удалить");
        remove->setProperty("record_id", employee.id());
        connect(remove, &QPushButton::clicked, this, &MainWindow::delete_employee);
        employees_table_->setCellWidget(i, 4, remove);
    }
}

void MainWindow::save_data(){ try{manager_.save(data_file_);statusBar()->showMessage("Данные сохранены",3000);}catch(const std::exception& e){QMessageBox::critical(this,"Ошибка сохранения",e.what());} }
void MainWindow::add_order(){ try{OrderDialog d(manager_,this,role_==UserRole::Client?current_client_id_:0);if(d.exec()==QDialog::Accepted){int id=1;for(const auto& o:manager_.orders())id=qMax(id,o.id()+1);manager_.add_order(d.create_order(id));refresh_all();save_data();}}catch(const std::exception& e){QMessageBox::warning(this,"Ошибка",e.what());} }
void MainWindow::edit_order(){int row=orders_table_->currentRow();if(row<0)return;int id=orders_table_->item(row,0)->text().toInt();for(const auto& o:manager_.orders())if(o.id()==id){if(role_==UserRole::Client&&o.client_id()!=current_client_id_)return;OrderDialog d(manager_,this,role_==UserRole::Client?current_client_id_:0,&o);if(d.exec()==QDialog::Accepted){try{manager_.update_order(d.create_order(id));refresh_all();save_data();}catch(const std::exception& e){QMessageBox::warning(this,"Ошибка",e.what());}}return;}}
void MainWindow::delete_order(){
    int r=orders_table_->currentRow();
    if(r<0)return;
    int id=orders_table_->item(r,0)->text().toInt();
    for(const auto& o:manager_.orders())if(o.id()==id){
        if(role_==UserRole::Client&&o.client_id()!=current_client_id_)return;
        QMessageBox confirmation(this);
        confirmation.setWindowTitle("Удаление заказа");
        confirmation.setText("Удалить выбранный заказ?");
        confirmation.setIcon(QMessageBox::Question);
        confirmation.setStandardButtons(QMessageBox::Yes|QMessageBox::No);
        confirmation.button(QMessageBox::Yes)->setText("Да");
        confirmation.button(QMessageBox::No)->setText("Нет");
        if(confirmation.exec()==QMessageBox::Yes){
            manager_.remove_order(id);
            refresh_all();
            save_data();
        }
        return;
    }
}
void MainWindow::add_client() {
    QDialog dialog(this);
    dialog.setWindowTitle("Добавление клиента");
    dialog.resize(650, 760);
    auto* outer = new QVBoxLayout(&dialog);
    auto* scroll = new QScrollArea(&dialog);
    scroll->setWidgetResizable(true);
    auto* page = new QWidget;
    auto* form = new QFormLayout(page);
    form->setLabelAlignment(Qt::AlignRight | Qt::AlignVCenter);
    form->setFormAlignment(Qt::AlignHCenter | Qt::AlignTop);
    const QStringList labels = {
        "ФИО:", "Телефон:", "Электронная почта:", "Адрес:", "Документ:",
        "Основание полномочий:", "Наименование организации:", "УНП:", "ОКПО:",
        "Расчётный счёт:", "Банк:", "БИК:", "Логин:", "Пароль:"
    };
    QList<QLineEdit*> edits;
    for (const QString& label : labels) {
        auto* edit = new QLineEdit;
        edit->setMinimumWidth(330);
        edit->setAlignment(Qt::AlignCenter);
        if (label == "Телефон:") edit->setPlaceholderText("+375 33 123-45-67");
        if (label == "Пароль:") edit->setEchoMode(QLineEdit::Password);
        form->addRow(label, edit);
        edits << edit;
    }
    scroll->setWidget(page);
    outer->addWidget(scroll, 1);
    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Save | QDialogButtonBox::Cancel);
    buttons->button(QDialogButtonBox::Save)->setText("Сохранить");
    buttons->button(QDialogButtonBox::Cancel)->setText("Отмена");
    connect(buttons, &QDialogButtonBox::accepted, &dialog, [&]() {
        if (!has_full_name(edits[0]->text())) {
            QMessageBox::warning(&dialog, "Ошибка", "Введите фамилию, имя и отчество.");
            edits[0]->setFocus(); return;
        }
        if (!QRegularExpression(R"(^\+375 (25|29|33|44) \d{3}-\d{2}-\d{2}$)").match(edits[1]->text().trimmed()).hasMatch()) {
            QMessageBox::warning(&dialog, "Ошибка", "Телефон должен быть в формате +375 33 123-45-67.");
            edits[1]->setFocus(); return;
        }
        if (!QRegularExpression(R"(^[^\s@]+@[^\s@]+\.[^\s@]+$)").match(edits[2]->text().trimmed()).hasMatch()) {
            QMessageBox::warning(&dialog, "Ошибка", "Введите корректную электронную почту.");
            edits[2]->setFocus(); return;
        }
        if (edits[12]->text().trimmed().isEmpty() || edits[13]->text().isEmpty()) {
            QMessageBox::warning(&dialog, "Ошибка", "Логин и пароль обязательны."); return;
        }
        dialog.accept();
    });
    connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    outer->addWidget(buttons);
    if (dialog.exec() != QDialog::Accepted) return;
    QStringList v;
    for (auto* edit : edits) v << edit->text().trimmed();
    try {
        int id = 1;
        for (const auto& client : manager_.clients()) {
            id = qMax(id, client.id() + 1);
            if (client.login().compare(v[12], Qt::CaseInsensitive) == 0)
                throw ValidationException("Логин уже занят");
        }
        manager_.add_client(Client(id, v[0], v[1], v[2], v[12], password_hash(v[13]),
            v[3], v[4], v[5], v[6], v[7], v[8], v[9], v[10], v[11]));
        refresh_all(); save_data();
    } catch (const std::exception& error) {
        QMessageBox::warning(this, "Ошибка", error.what());
    }
}
void MainWindow::add_service() {
    QDialog dialog(this);
    dialog.setWindowTitle("Добавление услуги");
    dialog.resize(520, 620);
    auto* layout = new QVBoxLayout(&dialog);
    auto* form = new QFormLayout;
    auto* name_edit = new QLineEdit;
    name_edit->setPlaceholderText("Название услуги");
    auto* description_edit = new QLineEdit;
    description_edit->setPlaceholderText("Описание услуги");
    auto* price_spin = new QDoubleSpinBox;
    price_spin->setRange(0.0, 1000000.0);
    price_spin->setDecimals(2);
    price_spin->setSuffix(" BYN");
    form->addRow("Название:", name_edit);
    form->addRow("Описание:", description_edit);
    form->addRow("Цена:", price_spin);
    layout->addLayout(form);
    layout->addWidget(new QLabel("Персонал, который выполняет эту услугу:"));
    auto* staff_list = new QListWidget;
    staff_list->setAlternatingRowColors(true);
    for (const auto& employee : manager_.employees()) {
        auto* item = new QListWidgetItem(
            employee.full_name() + " — " + employee.position(), staff_list);
        item->setData(Qt::UserRole, employee.full_name() + " — " + employee.position());
        item->setFlags(item->flags() | Qt::ItemIsUserCheckable);
        item->setCheckState(Qt::Unchecked);
    }
    layout->addWidget(staff_list, 1);
    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Save | QDialogButtonBox::Cancel);
    buttons->button(QDialogButtonBox::Save)->setText("Сохранить");
    buttons->button(QDialogButtonBox::Cancel)->setText("Отмена");
    connect(buttons, &QDialogButtonBox::accepted, &dialog, [&]() {
        if (name_edit->text().trimmed().isEmpty()) {
            QMessageBox::warning(&dialog, "Ошибка", "Введите название услуги.");
            name_edit->setFocus();
            return;
        }
        dialog.accept();
    });
    connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    layout->addWidget(buttons);
    if (dialog.exec() != QDialog::Accepted) return;

    QStringList assigned;
    for (int i = 0; i < staff_list->count(); ++i) {
        const auto* item = staff_list->item(i);
        if (item->checkState() == Qt::Checked) assigned << item->data(Qt::UserRole).toString();
    }
    int id = 1;
    for (const auto& service : manager_.services()) id = qMax(id, service.id() + 1);
    manager_.add_service(Service(id, name_edit->text().trimmed(),
                                 description_edit->text().trimmed(),
                                 price_spin->value(), assigned));
    refresh_all();
    save_data();
}
void MainWindow::add_dish(){
    QDialog dialog(this); dialog.setWindowTitle("Добавление блюда"); auto* layout=new QVBoxLayout(&dialog); auto* form=new QFormLayout;
    auto* category=new QComboBox; category->addItems({"Закуски","Горячие блюда","Десерты","Напитки","Салаты","Выпечка","Гарниры"});
    auto* name=new QLineEdit; name->setAlignment(Qt::AlignCenter); name->setMinimumWidth(260); auto* price=new QDoubleSpinBox; price->setRange(0,100000); price->setDecimals(2); price->setSuffix(" BYN"); price->setButtonSymbols(QAbstractSpinBox::NoButtons); price->setAlignment(Qt::AlignCenter);
    form->addRow("Категория:",category); form->addRow("Название:",name); form->addRow("Цена порции:",price); layout->addLayout(form);
    auto* buttons=new QDialogButtonBox(QDialogButtonBox::Save|QDialogButtonBox::Cancel); buttons->button(QDialogButtonBox::Save)->setText("Сохранить"); buttons->button(QDialogButtonBox::Cancel)->setText("Отмена");
    connect(buttons,&QDialogButtonBox::accepted,&dialog,&QDialog::accept); connect(buttons,&QDialogButtonBox::rejected,&dialog,&QDialog::reject); layout->addWidget(buttons);
    if(dialog.exec()!=QDialog::Accepted)return; if(name->text().trimmed().isEmpty()){QMessageBox::warning(this,"Ошибка","Введите название блюда.");return;}
    int id=1;for(const auto& f:manager_.foods())id=qMax(id,f->id()+1);QString c=category->currentText();std::shared_ptr<Food> f;
    if(c=="Закуски")f=std::make_shared<Appetizer>(id,name->text().trimmed(),price->value());else if(c=="Горячие блюда")f=std::make_shared<HotDish>(id,name->text().trimmed(),price->value());else if(c=="Десерты")f=std::make_shared<Dessert>(id,name->text().trimmed(),price->value());else if(c=="Напитки")f=std::make_shared<Drink>(id,name->text().trimmed(),price->value());else if(c=="Салаты")f=std::make_shared<Salad>(id,name->text().trimmed(),price->value());else if(c=="Выпечка")f=std::make_shared<Bakery>(id,name->text().trimmed(),price->value());else f=std::make_shared<SideDish>(id,name->text().trimmed(),price->value());
    manager_.add_food(f);refresh_all();save_data();
}
void MainWindow::add_employee(){
    QDialog dialog(this); dialog.setWindowTitle("Добавление сотрудника"); auto* layout=new QVBoxLayout(&dialog); auto* form=new QFormLayout;
    auto* name=new QLineEdit; name->setAlignment(Qt::AlignCenter); name->setMinimumWidth(260); auto* position=new QComboBox; position->setMinimumWidth(260); position->setEditable(false); position->addItems({"Шеф-повар","Повар","Повар холодного цеха","Кондитер","Мастер по установке оборудования","Официант","Бармен","Менеджер","Администратор мероприятия","Координатор мероприятий","Водитель-экспедитор"}); auto* phone=new QLineEdit; phone->setAlignment(Qt::AlignCenter); phone->setMinimumWidth(260); phone->setPlaceholderText("+375 33 123-45-67");
    form->addRow("ФИО:",name); form->addRow("Должность:",position); form->addRow("Телефон:",phone); layout->addLayout(form);
    auto* buttons=new QDialogButtonBox(QDialogButtonBox::Save|QDialogButtonBox::Cancel); buttons->button(QDialogButtonBox::Save)->setText("Сохранить"); buttons->button(QDialogButtonBox::Cancel)->setText("Отмена"); connect(buttons,&QDialogButtonBox::accepted,&dialog,[&](){ if(!has_full_name(name->text())){QMessageBox::warning(&dialog,"Ошибка","Введите фамилию, имя и отчество.");name->setFocus();return;} if(!phone->text().trimmed().isEmpty()&&!QRegularExpression(R"(^\+375 (25|29|33|44) \d{3}-\d{2}-\d{2}$)").match(phone->text().trimmed()).hasMatch()){QMessageBox::warning(&dialog,"Ошибка","Телефон должен быть в формате +375 33 123-45-67.");phone->setFocus();return;} dialog.accept();}); connect(buttons,&QDialogButtonBox::rejected,&dialog,&QDialog::reject); layout->addWidget(buttons);
    if(dialog.exec()!=QDialog::Accepted)return; try{int id=1;for(const auto& e:manager_.employees())id=qMax(id,e.id()+1);manager_.add_employee(Employee(id,name->text().trimmed(),position->currentText(),phone->text().trimmed()));refresh_all();save_data();}catch(const std::exception& e){QMessageBox::warning(this,"Ошибка",e.what());}
}

void MainWindow::delete_client() {
    auto* button = qobject_cast<QPushButton*>(sender());
    if (!button) return;
    const int id = button->property("record_id").toInt();
    auto answer = QMessageBox::question(this, "Удаление клиента",
        "Удалить выбранного клиента?", QMessageBox::Yes | QMessageBox::No);
    if (answer != QMessageBox::Yes) return;
    try {
        manager_.remove_client(id);
        refresh_all();
        save_data();
    } catch (const std::exception& e) {
        QMessageBox::warning(this, "Удаление клиента", e.what());
    }
}

void MainWindow::delete_employee() {
    auto* button = qobject_cast<QPushButton*>(sender());
    if (!button) return;
    const int id = button->property("record_id").toInt();
    auto answer = QMessageBox::question(this, "Удаление сотрудника",
        "Удалить выбранного сотрудника?", QMessageBox::Yes | QMessageBox::No);
    if (answer != QMessageBox::Yes) return;
    try {
        manager_.remove_employee(id);
        refresh_all();
        save_data();
    } catch (const std::exception& e) {
        QMessageBox::warning(this, "Удаление сотрудника", e.what());
    }
}

void MainWindow::create_contract(int order_id){
    const Order* order=nullptr;
    const Client* client=nullptr;
    for(const auto& value:manager_.orders()) if(value.id()==order_id) order=&value;
    if(!order) return;
    for(const auto& value:manager_.clients()) if(value.id()==order->client_id()) client=&value;

    const QString client_name=(client?client->full_name():order->client_name()).toHtmlEscaped();
    const QString client_phone=client?client->phone().toHtmlEscaped():QString("________________________");
    const QString client_email=client?client->email().toHtmlEscaped():QString("________________________");
    const auto contract_value = [](const QString& value) {
        return value.trimmed().isEmpty() ? QString("________________________") : value.toHtmlEscaped();
    };
    const QString client_address=contract_value(client?client->address():QString());
    const QString client_document=contract_value(client?client->document():QString());
    const QString client_basis=contract_value(client?client->authority_basis():QString());
    const QString client_org=contract_value(client?client->organization():QString());
    const QString client_unp=contract_value(client?client->unp():QString());
    const QString client_okpo=contract_value(client?client->okpo():QString());
    const QString client_account=contract_value(client?client->bank_account():QString());
    const QString client_bank=contract_value(client?client->bank():QString());
    const QString client_bik=contract_value(client?client->bik():QString());
    const QString executor_name="CateringBY";
    const QString executor_address="г. Минск, ул. Примерная, 10";
    const QString executor_phone="+375 29 000-00-00";
    const QString executor_email="info@cateringby.example";
    const QString executor_basis="Устава (учебный пример)";
    const QString executor_account="BY00XXXX00000000000000000000 (учебный пример)";
    const QString executor_bank="Учебный банк, г. Минск (условное наименование)";
    const QString executor_bik="XXXXBY2X (учебный пример)";

    QString rows;
    for(const auto& line:order->lines()){
        const bool per_guest=line.item_name.contains("аренда посуды",Qt::CaseInsensitive)
            || line.item_name.contains("аренда оборудования",Qt::CaseInsensitive);
        rows += QString("<tr><td>%1</td><td>%2</td><td>%3</td><td>%4 BYN</td></tr>")
            .arg(line.item_name.toHtmlEscaped())
            .arg(line.quantity)
            .arg(line.unit_price,0,'f',2)
            .arg(line.quantity*line.unit_price,0,'f',2);
        Q_UNUSED(per_guest);
    }
    if(rows.isEmpty()) rows="<tr><td colspan='4'>Состав заказа не указан</td></tr>";

    QMap<QString,QStringList> staff_by_role;
    QSet<QString> seen_entries;
    for(const QString& entry:order->assigned_employees()){
        const QString normalized=entry.simplified();
        if(normalized.isEmpty() || seen_entries.contains(normalized)) continue;
        seen_entries.insert(normalized);
        const int separator=normalized.indexOf("—");
        if(separator<0){ staff_by_role["Персонал"].append(normalized.toHtmlEscaped()); continue; }
        const QString employee_name=normalized.left(separator).trimmed().toHtmlEscaped();
        const QString role=normalized.mid(separator+1).trimmed();
        if(!employee_name.isEmpty() && !staff_by_role[role].contains(employee_name))
            staff_by_role[role].append(employee_name);
    }
    QString staff_html;
    for(auto it=staff_by_role.cbegin();it!=staff_by_role.cend();++it)
        staff_html += QString("<tr><td>%1</td><td>%2</td></tr>")
            .arg(it.key().toHtmlEscaped()).arg(it.value().join(", "));
    if(staff_html.isEmpty()) staff_html="<tr><td colspan='2'>________________________</td></tr>";

    const QString html=QString(R"(
<html><head><meta charset="utf-8"><style>
body{font-family:"Times New Roman",serif;font-size:11pt;color:#111;line-height:1.35}
h1{text-align:center;font-size:15pt;text-transform:uppercase;margin-bottom:4px}
h2{font-size:12pt;text-align:center;margin-top:18px}
p{text-align:justify;margin:7px 0}
table{width:100%;border-collapse:collapse;margin:8px 0}
td,th{border:1px solid #333;padding:6px;text-align:left;vertical-align:top}
th{text-align:center}
.signature td{height:65px;width:50%}
.requisites td{width:50%;height:160px}
.center{text-align:center}
</style></head><body>
<h1>ДОГОВОР № %1</h1>
<p class="center"><b>оказания услуг кейтеринга</b></p>
<p>г. Минск <span style="float:right">%11</span></p>

<p><b>Исполнитель:</b> %12, УНП 192039638, ОКПО 100123456, в лице директора Иванова А.А.,
действующего на основании %16, с одной стороны, и</p>
<p><b>Заказчик:</b> %2, документ/основание полномочий: %13, %14,
с другой стороны, совместно именуемые «Стороны», заключили настоящий Договор о нижеследующем:</p>

<h2>1. ПРЕДМЕТ ДОГОВОРА</h2>
<p>1.1. Исполнитель обязуется по заданию Заказчика оказать услуги кейтеринга (организация питания
и обслуживание мероприятия), а Заказчик обязуется принять и оплатить оказанные услуги на условиях
настоящего Договора.</p>
<p>1.2. Мероприятие: <b>%3</b>. Дата проведения: <b>%4</b>. Место проведения (адрес):
<b>%5</b>. Планируемое количество гостей: <b>%6 человек</b>.</p>
<p>1.3. Состав заказа, перечень блюд и дополнительных услуг, а также их стоимость определяются
разделом 2 настоящего Договора и являются его неотъемлемой частью.</p>

<h2>2. СОСТАВ УСЛУГ И ЦЕНА ДОГОВОРА</h2>
<table><tr><th>№</th><th>Наименование блюда / услуги</th><th>Количество</th><th>Стоимость, BYN</th></tr>%7</table>
<p><b>2.1. Общая стоимость услуг по настоящему Договору составляет %8 BYN.</b></p>
<p>2.2. Стоимость аренды посуды и оборудования определяется с учётом количества гостей и тарифов,
действующих на дату оформления заказа.</p>
<p>2.3. Порядок и сроки оплаты: __________________________________________________________.</p>

<h2>3. ПРАВА И ОБЯЗАННОСТИ СТОРОН</h2>
<p>3.1. Исполнитель обязуется оказать услуги в согласованном объёме, обеспечить надлежащее качество
приготовления и подачи блюд, а также соблюдение применимых санитарных требований.</p>
<p>3.2. Исполнитель вправе привлекать работников и иных лиц, необходимых для исполнения Договора,
оставаясь ответственным за организацию оказания услуг.</p>
<p>3.3. Заказчик обязуется своевременно предоставить достоверную информацию о мероприятии,
количестве гостей, месте и особенностях обслуживания, обеспечить доступ к месту проведения
мероприятия и оплатить услуги в согласованном размере.</p>
<p>3.4. Заказчик вправе получать информацию о ходе подготовки и требовать оказания услуг
в соответствии с согласованным заказом.</p>

<h2>4. ПОРЯДОК СДАЧИ И ПРИЁМКИ УСЛУГ</h2>
<p>4.1. По завершении мероприятия Заказчик принимает оказанные услуги. При наличии замечаний
Стороны фиксируют их письменно.</p>
<p>4.2. Изменение состава заказа, даты, места проведения или количества гостей оформляется
по согласованию Сторон.</p>

<h2>5. ОТВЕТСТВЕННОСТЬ СТОРОН И РАЗРЕШЕНИЕ СПОРОВ</h2>
<p>5.1. За неисполнение или ненадлежащее исполнение обязательств Стороны несут ответственность
в соответствии с настоящим Договором и законодательством Республики Беларусь.</p>
<p>5.2. Споры и разногласия разрешаются путём переговоров, а при недостижении согласия —
в порядке, установленном законодательством Республики Беларусь.</p>

<h2>6. СРОК ДЕЙСТВИЯ И ПРОЧИЕ УСЛОВИЯ</h2>
<p>6.1. Договор вступает в силу с момента его подписания Сторонами и действует до полного
исполнения обязательств.</p>
<p>6.2. Любые изменения и дополнения действительны при их согласовании Сторонами.</p>
<p>6.3. Договор составлен в двух экземплярах, имеющих равную юридическую силу, по одному
для каждой из Сторон.</p>

<h2>7. РЕКВИЗИТЫ И ПОДПИСИ СТОРОН</h2>
<table class="requisites"><tr>
<td><b>ЗАКАЗЧИК</b><br>
Ф.И.О./наименование: %2<br>
Адрес: %15<br>
Телефон: %9<br>
Электронная почта: %10<br>
Документ: %13<br>
Основание полномочий: %14<br>
Организация: %17<br>
УНП: %18<br>
ОКПО: %19<br>
Р/с: %20<br>
Банк: %21<br>
БИК: %22</td>
<td><b>ИСПОЛНИТЕЛЬ</b><br>
Наименование: %12<br>
Адрес: %23<br>
Телефон: %24<br>
Электронная почта: %25<br>
УНП: 192039638<br>
ОКПО: 100123456<br>
Р/с: %26<br>
Банк: %27<br>
БИК: %28</td>
</tr></table>
<table class="signature"><tr>
<td><b>Заказчик</b><br><br>________________ /%2/<br>М.П. (при наличии)</td>
<td><b>Исполнитель</b><br><br>________________ /____________________/<br>М.П. (при наличии)</td>
</tr></table>
</body></html>)")
        .arg(order->id())
        .arg(client_name)
        .arg(order->event_type().toHtmlEscaped())
        .arg(order->event_date().toString("dd.MM.yyyy"))
        .arg(order->address().toHtmlEscaped())
        .arg(order->guest_count())
        .arg(rows)
        .arg(order->total_cost(),0,'f',2)
        .arg(client_phone)
        .arg(client_email)
        .arg(QLocale(QLocale::Russian, QLocale::Belarus).toString(QDate::currentDate(), "«dd» MMMM yyyy г."))
        .arg(executor_name).arg(client_document).arg(client_basis).arg(client_address)
        .arg(executor_basis).arg(client_org).arg(client_unp).arg(client_okpo)
        .arg(client_account).arg(client_bank).arg(client_bik)
        .arg(executor_address).arg(executor_phone).arg(executor_email)
        .arg(executor_account).arg(executor_bank).arg(executor_bik);

    const QString desktop=QStandardPaths::writableLocation(QStandardPaths::DesktopLocation);
    const QString file=QDir(desktop).filePath(QString("Договор_кейтеринг_%1.pdf").arg(order->id()));
    QPdfWriter writer(file);
    writer.setPageSize(QPageSize(QPageSize::A4));
    writer.setResolution(96);
    QTextDocument document;
    document.setHtml(html);
    document.print(&writer);
    QMessageBox::information(this,"Договор сформирован",
        QString("Договор сохранён на рабочем столе:\n%1").arg(file));
}

