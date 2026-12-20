#include "OrderDialog.h"
#include "ValidationException.h"
#include "Appetizer.h"
#include "HotDish.h"
#include "Dessert.h"
#include <QVBoxLayout>
#include <QScrollArea>
#include <QFormLayout>
#include <QDialogButtonBox>
#include <QHeaderView>
#include <QGroupBox>
#include <QPushButton>
#include <QAbstractSpinBox>
#include <QCheckBox>
#include <QListWidget>
#include <QToolButton>
#include <QMenu>
#include <QSplitter>
#include <QStackedWidget>
#include <QHBoxLayout>
#include <QFrame>
#include <QMessageBox>
#include <QRegularExpression>
#include <QRegularExpressionValidator>
#include <QDate>
#include <QMap>
#include <QInputDialog>
#include <algorithm>

OrderDialog::OrderDialog(CateringManager& manager, QWidget* parent, int fixed_client_id, const Order* existing_order)
    : QDialog(parent), manager_(manager), fixed_client_id_(fixed_client_id), existing_order_(existing_order) {
    setWindowTitle(existing_order ? "Изменение заказа" : "Оформление заказа");
    resize(1120, 900);
    auto* outer_layout = new QVBoxLayout(this);
    auto* scroll_area = new QScrollArea(this);
    scroll_area->setWidgetResizable(true);
    scroll_area->setFrameShape(QFrame::NoFrame);
    scroll_area->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    scroll_area->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    scroll_area->viewport()->setAttribute(Qt::WA_OpaquePaintEvent, false);
    auto* content_widget = new QWidget;
    auto* main_layout = new QVBoxLayout(content_widget);
    auto* steps = new QStackedWidget(content_widget);
    auto* info_page = new QWidget;
    auto* menu_page = new QWidget;
    auto* services_page = new QWidget;
    auto* info_layout = new QVBoxLayout(info_page);
    auto* menu_layout = new QVBoxLayout(menu_page);
    auto* services_layout = new QVBoxLayout(services_page);
    steps->addWidget(info_page);
    steps->addWidget(menu_page);
    steps->addWidget(services_page);
    auto* info_heading = new QLabel("ЭТАП 1 ИЗ 3 — ИНФОРМАЦИЯ О МЕРОПРИЯТИИ");
    info_heading->setStyleSheet("font-size:16px;font-weight:700;color:#176b55;padding:8px;");
    info_layout->addWidget(info_heading);
    auto* menu_heading = new QLabel("ЭТАП 2 ИЗ 3 — ВЫБОР БЛЮД");
    menu_heading->setStyleSheet("font-size:16px;font-weight:700;color:#176b55;padding:8px;");
    menu_layout->addWidget(menu_heading);
    auto* services_heading = new QLabel("ЭТАП 3 ИЗ 3 — ДОПОЛНИТЕЛЬНЫЕ УСЛУГИ И ПЕРСОНАЛ");
    services_heading->setStyleSheet("font-size:16px;font-weight:700;color:#176b55;padding:8px;");
    services_layout->addWidget(services_heading);
    auto* form = new QFormLayout;
    client_combo_ = new QComboBox; client_combo_->setMinimumWidth(260);
    for (const auto& client : manager_.clients()) client_combo_->addItem(client.full_name(), client.id());
    if (fixed_client_id_ > 0) {
        int idx = client_combo_->findData(fixed_client_id_);
        if (idx >= 0) client_combo_->setCurrentIndex(idx);
        client_combo_->setEnabled(false);
    }
    event_combo_ = new QComboBox; event_combo_->setMinimumWidth(260);
    event_combo_->addItems({"Банкет", "Свадьба", "Корпоратив", "Фуршет", "Деловое мероприятие", "День рождения", "Другое"});
    date_edit_ = new QLineEdit;
    date_edit_->setPlaceholderText("ДД.ММ.ГГГГ");
    date_edit_->setAlignment(Qt::AlignCenter);
    date_edit_->setMaxLength(10);
    date_edit_->setInputMethodHints(Qt::ImhDigitsOnly);
    date_edit_->setValidator(new QRegularExpressionValidator(QRegularExpression(R"(^[0-9.]{0,10}$)"), date_edit_));
    date_edit_->setText(QDate::currentDate().addDays(7).toString("dd.MM.yyyy"));
    connect(date_edit_, &QLineEdit::textEdited, this, [this](const QString& input) {
        QString digits;
        for (const QChar ch : input) if (ch.isDigit()) digits += ch;
        if (digits.size() > 8) digits = digits.left(8);
        QString formatted;
        if (digits.size() > 4) formatted = digits.left(2) + "." + digits.mid(2, 2) + "." + digits.mid(4);
        else if (digits.size() > 2) formatted = digits.left(2) + "." + digits.mid(2);
        else formatted = digits;
        if (formatted != input) {
            const int cursor = formatted.size();
            date_edit_->setText(formatted);
            date_edit_->setCursorPosition(cursor);
        }
    });
    address_edit_ = new QLineEdit; address_edit_->setAlignment(Qt::AlignCenter); address_edit_->setPlaceholderText("Улица, дом, помещение");
    guest_spin_ = new QSpinBox; guest_spin_->setRange(1, 10000); guest_spin_->setValue(30);
    guest_spin_->setButtonSymbols(QAbstractSpinBox::NoButtons);
    guest_spin_->setMinimumWidth(110);
    guest_spin_->setAlignment(Qt::AlignCenter); guest_spin_->setStyleSheet("QSpinBox { padding: 5px 8px; min-height: 28px; font-size: 14px; }");
    form->addRow("Клиент:", client_combo_); form->addRow("Тип мероприятия:", event_combo_);
    form->addRow("Дата:", date_edit_); form->addRow("Адрес:", address_edit_); form->addRow("Количество гостей:", guest_spin_);
    info_layout->addLayout(form);
    menu_layout->addWidget(new QLabel("Поиск блюд:"));
    search_edit_ = new QLineEdit; search_edit_->setPlaceholderText("Введите название блюда или категорию..."); menu_layout->addWidget(search_edit_);
    menu_layout->addWidget(new QLabel("Меню — сначала добавьте блюдо, затем укажите его количество:"));
    auto* smart_menu_button = new QPushButton("Умный подбор меню");
    smart_menu_button->setToolTip("Подберёт базовый сбалансированный набор блюд с учётом количества гостей.");
    menu_layout->addWidget(smart_menu_button);
    dish_table_ = new QTableWidget; dish_table_->setColumnCount(5);
    dish_table_->setHorizontalHeaderLabels({"Блюдо", "Категория", "Цена, BYN", "Добавить в заказ", "Количество"});
    dish_table_->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    dish_table_->setMinimumHeight(260);
    dish_table_->setAlternatingRowColors(false);
    dish_table_->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
    dish_table_->setHorizontalScrollMode(QAbstractItemView::ScrollPerPixel);
    dish_table_->verticalHeader()->setDefaultSectionSize(38);
    dish_table_->setStyleSheet("QTableWidget { background: white; gridline-color: #e6ece9; }");
    dish_table_->setSelectionBehavior(QAbstractItemView::SelectRows);
    dish_table_->setRowCount(manager_.foods().size());
    for (int i=0;i<manager_.foods().size();++i) {
        const auto& food=manager_.foods()[i];
        dish_table_->setItem(i,0,new QTableWidgetItem(food->name()));
        dish_table_->setItem(i,1,new QTableWidgetItem(food->category()));
        dish_table_->setItem(i,2,new QTableWidgetItem(QString::number(food->price(),'f',2)));
        auto* selected=new QCheckBox;
        selected->setProperty("item_name",food->name());
        auto* qty=new QSpinBox; qty->setRange(1,100000); qty->setValue(guest_spin_->value());
        qty->setButtonSymbols(QAbstractSpinBox::NoButtons);
        qty->setMinimumWidth(125); qty->setAlignment(Qt::AlignCenter); qty->setStyleSheet("QSpinBox { padding: 5px 8px; min-height: 28px; font-size: 14px; }");
        qty->setEnabled(false);
        qty->setProperty("unit_price",food->price()); qty->setProperty("item_name",food->name()); qty->setProperty("category",food->category());
        dish_table_->setCellWidget(i,3,selected);
        dish_table_->setCellWidget(i,4,qty);
        connect(selected,&QCheckBox::toggled,this,[this,qty](bool checked){
            const bool enabled=checked;
            qty->setEnabled(enabled);
            if(enabled && qty->value()<1) qty->setValue(guest_spin_->value());
            update_total();
        });
        connect(qty,qOverload<int>(&QSpinBox::valueChanged),this,&OrderDialog::update_total);
    }
    connect(smart_menu_button, &QPushButton::clicked, this, [this]() {
        bool budget_ok = false;
        const double budget = QInputDialog::getDouble(this, "Параметры умного меню",
            "Бюджет на одного гостя (BYN):", 35.0, 5.0, 1000.0, 2, &budget_ok);
        if (!budget_ok) return;

        const int guests = guest_spin_->value();
        const QString event = event_combo_->currentText();
        const bool buffet = event == "Фуршет";
        const bool formal = event == "Деловое мероприятие" || event == "Корпоратив";
        const bool celebration = event == "Свадьба" || event == "День рождения" || event == "Банкет";

        int varieties_per_category = 1;
        if (budget < 15.0) { varieties_per_category = 1; }
        else if (budget < 25.0) { varieties_per_category = 1; }
        else if (budget < 40.0) { varieties_per_category = 2; }
        else if (budget < 60.0) { varieties_per_category = 3; }
        else if (budget < 90.0) { varieties_per_category = 4; }
        else { varieties_per_category = 5; }

        QMap<QString, int> category_limits;
        category_limits["Закуски"] = buffet ? varieties_per_category + 1 : varieties_per_category;
        category_limits["Салаты"] = formal ? qMax(1, varieties_per_category - 1) : varieties_per_category;
        category_limits["Горячие блюда"] = buffet ? qMax(1, varieties_per_category - 1) : varieties_per_category;
        category_limits["Десерты"] = celebration ? varieties_per_category : qMax(1, varieties_per_category - 1);
        category_limits["Напитки"] = varieties_per_category + 1;
        category_limits["Выпечка"] = buffet ? varieties_per_category : qMax(1, varieties_per_category - 1);
        category_limits["Гарниры"] = varieties_per_category;

        for (int i = 0; i < dish_table_->rowCount(); ++i)
            qobject_cast<QCheckBox*>(dish_table_->cellWidget(i, 3))->setChecked(false);

        struct Candidate { int row; double price; QString name; };
        double estimated_per_guest = 0.0;
        int chosen = 0;
        QStringList selected_names;
        for (auto it = category_limits.cbegin(); it != category_limits.cend(); ++it) {
            QVector<Candidate> candidates;
            for (int i = 0; i < dish_table_->rowCount(); ++i) {
                if (dish_table_->item(i, 1)->text().compare(it.key(), Qt::CaseInsensitive) == 0)
                    candidates.append({i, dish_table_->item(i, 2)->text().toDouble(), dish_table_->item(i, 0)->text()});
            }
            std::sort(candidates.begin(), candidates.end(), [budget](const Candidate& a, const Candidate& b) {
                return budget >= 60.0 ? a.price > b.price : a.price < b.price;
            });
            const int count = qMin(it.value(), candidates.size());
            for (int j = 0; j < count; ++j) {
                const Candidate& item = candidates[j];
                auto* check = qobject_cast<QCheckBox*>(dish_table_->cellWidget(item.row, 3));
                auto* quantity = qobject_cast<QSpinBox*>(dish_table_->cellWidget(item.row, 4));
                check->setChecked(true);
                double portions_per_guest = 1.0;
                if (it.key() == "Закуски") portions_per_guest = buffet ? 2.0 : 1.5;
                else if (it.key() == "Салаты") portions_per_guest = 0.7;
                else if (it.key() == "Горячие блюда") portions_per_guest = 1.0;
                else if (it.key() == "Напитки") portions_per_guest = 2.0;
                else if (it.key() == "Десерты") portions_per_guest = 1.0;
                else if (it.key() == "Выпечка") portions_per_guest = 0.5;
                else if (it.key() == "Гарниры") portions_per_guest = 0.8;
                const int portions = qMax(1, qRound(guests * portions_per_guest));
                quantity->setValue(portions);
                estimated_per_guest += item.price * portions / guests;
                selected_names << item.name;
                ++chosen;
            }
        }

        QString budget_level;
        if (budget < 15.0) budget_level = "Эконом: компактный набор основных блюд";
        else if (budget < 25.0) budget_level = "Базовый: основные категории без избыточного разнообразия";
        else if (budget < 40.0) budget_level = "Стандарт: сбалансированный выбор";
        else if (budget < 60.0) budget_level = "Расширенный: больше разновидностей и порций";
        else if (budget < 90.0) budget_level = "Премиум: расширенный выбор, включая более дорогие позиции";
        else budget_level = "Максимальный: максимально разнообразный набор из каталога";

        QString advice;
        if (chosen == 0) advice = "В каталоге нет подходящих блюд. Добавьте позиции и повторите подбор.";
        else if (estimated_per_guest > budget) advice = "Даже выбранный набор превышает бюджет. Уменьшите порции или замените отдельные блюда вручную.";
        else advice = "Подбор выполнен. Вы можете открыть список блюд, убрать лишние позиции или изменить количество.";
        QMessageBox::information(this, "Персональное меню",
            QString("Мероприятие: %1\nГостей: %2\nБюджет на гостя: %3 BYN\nУровень меню: %4\nОриентировочная стоимость блюд на гостя: %5 BYN\nВыбрано позиций: %6\n\n%7\n\nКоличество порций рассчитывается от числа гостей и категории блюда, а не уменьшается из-за бюджета. Бюджет влияет на выбор разновидностей и ценовой уровень.")
            .arg(event).arg(guests).arg(budget, 0, 'f', 2).arg(budget_level)
            .arg(estimated_per_guest, 0, 'f', 2).arg(chosen).arg(advice));
        update_total();
    });
    menu_layout->addWidget(dish_table_, 1);
    services_layout->addWidget(new QLabel("Поиск услуг:"));
    service_search_edit_ = new QLineEdit;
    service_search_edit_->setPlaceholderText("Введите название услуги...");
    services_layout->addWidget(service_search_edit_);
    services_layout->addWidget(new QLabel("Дополнительные услуги:"));
    service_table_=new QTableWidget; service_table_->setColumnCount(5); service_table_->setHorizontalHeaderLabels({"Услуга","Тариф","Стоимость","Добавить","Персонал услуги"});
    service_table_->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    service_table_->setMinimumHeight(180);
    service_table_->setAlternatingRowColors(false);
    service_table_->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
    service_table_->setHorizontalScrollMode(QAbstractItemView::ScrollPerPixel);
    service_table_->verticalHeader()->setDefaultSectionSize(38);
    service_table_->setStyleSheet("QTableWidget { background: white; gridline-color: #e6ece9; }");
    service_table_->setSelectionBehavior(QAbstractItemView::SelectRows);
    service_table_->setRowCount(manager_.services().size());
    for(int i=0;i<manager_.services().size();++i){
        const auto& service=manager_.services()[i];
        service_table_->setItem(i,0,new QTableWidgetItem(service.name()));
        service_table_->setItem(i,1,new QTableWidgetItem);
        service_table_->setItem(i,2,new QTableWidgetItem);
        auto* cb=new QCheckBox;
        cb->setProperty("base_price",service.price()); cb->setProperty("item_name",service.name());
        service_table_->setCellWidget(i,3,cb);
        auto* staff_button = new QToolButton;
        staff_button->setText("Список персонала");
        staff_button->setPopupMode(QToolButton::InstantPopup);
        auto* staff_menu = new QMenu(staff_button);
        if (service.assigned_employees().isEmpty()) {
            auto* empty_action = staff_menu->addAction("Персонал для услуги не назначен");
            empty_action->setEnabled(false);
        } else {
            for (const QString& employee : service.assigned_employees()) {
                auto* action = staff_menu->addAction(employee);
                action->setEnabled(false);
            }
        }
        staff_button->setMenu(staff_menu);
        service_table_->setCellWidget(i,4,staff_button);
        cb->setProperty("assigned_employees", service.assigned_employees());
        connect(cb,&QCheckBox::toggled,this,&OrderDialog::update_total);
    }
    services_layout->addWidget(service_table_, 1);
    main_layout->addWidget(steps, 1);
    scroll_area->setWidget(content_widget);
    outer_layout->addWidget(scroll_area, 1);
    total_label_=new QLabel; total_label_->setStyleSheet("font-size:18px;font-weight:700;color:#176b55;"); outer_layout->addWidget(total_label_);
    auto* navigation = new QHBoxLayout;
    auto* previous_button = new QPushButton("Назад");
    auto* next_button = new QPushButton("Далее");
    auto* save_button = new QPushButton("Сохранить заказ");
    auto* cancel_button = new QPushButton("Отмена");
    previous_button->setEnabled(false);
    save_button->setVisible(false);
    navigation->addWidget(previous_button);
    navigation->addStretch();
    navigation->addWidget(next_button);
    navigation->addWidget(save_button);
    navigation->addWidget(cancel_button);
    outer_layout->addLayout(navigation);
    auto update_navigation = [steps, previous_button, next_button, save_button]() {
        const int page = steps->currentIndex();
        previous_button->setEnabled(page > 0);
        next_button->setVisible(page < 2);
        save_button->setVisible(page == 2);
    };
    connect(previous_button, &QPushButton::clicked, this, [steps, update_navigation]() { steps->setCurrentIndex(qMax(0, steps->currentIndex() - 1)); update_navigation(); });
    connect(next_button, &QPushButton::clicked, this, [this, steps, update_navigation]() {
        if (steps->currentIndex() == 0) {
            const QDate parsed = QDate::fromString(date_edit_->text().trimmed(), "dd.MM.yyyy");
            if (!parsed.isValid() || parsed.toString("dd.MM.yyyy") != date_edit_->text().trimmed() || parsed < QDate::currentDate()) {
                QMessageBox::warning(this, "Проверьте дату", "Введите корректную дату мероприятия не раньше сегодняшнего дня.");
                date_edit_->setFocus(); date_edit_->selectAll(); return;
            }
            if (address_edit_->text().trimmed().isEmpty()) {
                QMessageBox::warning(this, "Проверьте данные", "Укажите адрес проведения мероприятия.");
                address_edit_->setFocus(); return;
            }
        }
        steps->setCurrentIndex(qMin(2, steps->currentIndex() + 1));
        update_navigation();
    });
    connect(save_button, &QPushButton::clicked, this, [this]() { try { create_order(existing_order_ ? existing_order_->id() : 1); accept(); } catch (const std::exception& e) { QMessageBox::warning(this, "Проверьте заказ", e.what()); date_edit_->setFocus(); date_edit_->selectAll(); } });
    connect(cancel_button, &QPushButton::clicked, this, &OrderDialog::reject);
    connect(search_edit_,&QLineEdit::textChanged,this,&OrderDialog::filter_food);
    connect(service_search_edit_,&QLineEdit::textChanged,this,&OrderDialog::filter_services);
    connect(guest_spin_,qOverload<int>(&QSpinBox::valueChanged),this,&OrderDialog::update_total);
    if(existing_order){
        int idx=client_combo_->findData(existing_order->client_id()); if(idx>=0) client_combo_->setCurrentIndex(idx);
        event_combo_->setCurrentText(existing_order->event_type()); date_edit_->setText(existing_order->event_date().toString("dd.MM.yyyy")); address_edit_->setText(existing_order->address()); guest_spin_->setValue(existing_order->guest_count());
        const auto lines=existing_order->lines();
        for(int i=0;i<dish_table_->rowCount();++i){
            auto* selected=qobject_cast<QCheckBox*>(dish_table_->cellWidget(i,3));
            auto* spin=qobject_cast<QSpinBox*>(dish_table_->cellWidget(i,4));
            for(const auto& line:lines) if(line.item_name==spin->property("item_name").toString()){
                selected->setChecked(true);
                spin->setValue(qMax(1,line.quantity));
            }
        }
        for(int i=0;i<service_table_->rowCount();++i){ auto* cb=qobject_cast<QCheckBox*>(service_table_->cellWidget(i,3)); for(const auto& line:lines) if(line.item_name==cb->property("item_name").toString()) cb->setChecked(true); }
    }
    update_total();
}
void OrderDialog::filter_food(const QString& text){ for(int i=0;i<dish_table_->rowCount();++i){ QString hay=dish_table_->item(i,0)->text()+" "+dish_table_->item(i,1)->text(); dish_table_->setRowHidden(i,!hay.contains(text,Qt::CaseInsensitive)); } }
void OrderDialog::filter_services(const QString& text){ for(int i=0;i<service_table_->rowCount();++i){ QString hay=service_table_->item(i,0)->text(); service_table_->setRowHidden(i,!hay.contains(text,Qt::CaseInsensitive)); } }
static bool is_guest_based_service(const QString& name) {
    return name.contains("аренда посуды", Qt::CaseInsensitive)
        || name.contains("аренда оборудования", Qt::CaseInsensitive);
}

static double guest_based_rate(const QString& name, double base_rate, int guests) {
    if (name.contains("аренда посуды", Qt::CaseInsensitive)) {
        if (guests <= 20) return base_rate;
        if (guests <= 50) return qMax(0.0, base_rate - 0.50);
        return qMax(0.0, base_rate - 1.00);
    }
    if (name.contains("аренда оборудования", Qt::CaseInsensitive)) {
        if (guests <= 20) return base_rate;
        if (guests <= 50) return qMax(0.0, base_rate - 1.00);
        return qMax(0.0, base_rate - 2.00);
    }
    return base_rate;
}

double OrderDialog::calculate_total() const {
    double total=0;
    for(int i=0;i<dish_table_->rowCount();++i){
        auto* selected=qobject_cast<QCheckBox*>(dish_table_->cellWidget(i,3));
        auto* spin=qobject_cast<QSpinBox*>(dish_table_->cellWidget(i,4));
        if(selected->isChecked()) total+=spin->value()*spin->property("unit_price").toDouble();
    }
    for(int i=0;i<service_table_->rowCount();++i){
        auto* cb=qobject_cast<QCheckBox*>(service_table_->cellWidget(i,3));
        if(cb->isChecked()){
            const QString name=cb->property("item_name").toString();
            const double base=cb->property("base_price").toDouble();
            const bool per_guest=is_guest_based_service(name);
            const double rate=per_guest?guest_based_rate(name,base,guest_spin_->value()):base;
            total+=rate*(per_guest?guest_spin_->value():1);
        }
    }
    return total;
}
QStringList OrderDialog::assigned_employees() const {
    QStringList result;
    auto add_role = [&](const QString& role) {
        for (const auto& employee : manager_.employees()) {
            if (employee.position().contains(role, Qt::CaseInsensitive)) {
                const QString entry = employee.full_name() + " — " + employee.position();
                if (!result.contains(entry)) result << entry;
            }
        }
    };

    add_role("Повар");
    add_role("Шеф-повар");
    add_role("Менеджер");

    for (int i = 0; i < service_table_->rowCount(); ++i) {
        auto* selected = qobject_cast<QCheckBox*>(service_table_->cellWidget(i, 3));
        if (!selected || !selected->isChecked()) continue;
        const QStringList employees = selected->property("assigned_employees").toStringList();
        for (const QString& employee : employees)
            if (!employee.trimmed().isEmpty() && !result.contains(employee))
                result << employee;
    }

    for (int i = 0; i < dish_table_->rowCount(); ++i) {
        auto* selected = qobject_cast<QCheckBox*>(dish_table_->cellWidget(i, 3));
        auto* spin = qobject_cast<QSpinBox*>(dish_table_->cellWidget(i, 4));
        if (!selected || !spin || !selected->isChecked()) continue;
        const QString category = spin->property("category").toString();
        if (category == "Десерты") add_role("Кондитер");
    }
    return result;
}
void OrderDialog::update_total(){
    for(int i=0;i<service_table_->rowCount();++i){
        auto* cb=qobject_cast<QCheckBox*>(service_table_->cellWidget(i,3));
        const QString name=cb->property("item_name").toString();
        const double base=cb->property("base_price").toDouble();
        const bool per_guest=is_guest_based_service(name);
        const double rate=per_guest?guest_based_rate(name,base,guest_spin_->value()):base;
        service_table_->item(i,1)->setText(per_guest?QString("%1 BYN / гость").arg(rate,0,'f',2):QString("%1 BYN").arg(rate,0,'f',2));
        service_table_->item(i,2)->setText(QString("%1 BYN").arg(rate*(per_guest?guest_spin_->value():1),0,'f',2));
    }
    total_label_->setText(QString("Итого: %1 BYN").arg(calculate_total(),0,'f',2));
}
Order OrderDialog::create_order(int id) const {
    if(client_combo_->count()==0) throw ValidationException("Сначала добавьте клиента");
    const QDate event_date = QDate::fromString(date_edit_->text().trimmed(), "dd.MM.yyyy");
    if (!event_date.isValid() || event_date.toString("dd.MM.yyyy") != date_edit_->text().trimmed())
        throw ValidationException("Введите дату в формате ДД.ММ.ГГГГ.");
    if (event_date < QDate::currentDate())
        throw ValidationException("Дата мероприятия не может быть раньше сегодняшнего дня.");
    QVector<OrderLine> lines;
    for(int i=0;i<dish_table_->rowCount();++i){
        auto* selected=qobject_cast<QCheckBox*>(dish_table_->cellWidget(i,3));
        auto* s=qobject_cast<QSpinBox*>(dish_table_->cellWidget(i,4));
        if(selected->isChecked())
            lines.append({s->property("item_name").toString(),s->value(),s->property("unit_price").toDouble()});
    }
    for(int i=0;i<service_table_->rowCount();++i){
        auto* cb=qobject_cast<QCheckBox*>(service_table_->cellWidget(i,3));
        if(cb->isChecked()){
            const QString name=cb->property("item_name").toString();
            const double base=cb->property("base_price").toDouble();
            const bool per_guest=is_guest_based_service(name);
            const double rate=per_guest?guest_based_rate(name,base,guest_spin_->value()):base;
            lines.append({name,per_guest?guest_spin_->value():1,rate});
        }
    }
    return Order(id,client_combo_->currentData().toInt(),client_combo_->currentText(),event_date,event_combo_->currentText(),address_edit_->text().trimmed(),guest_spin_->value(),existing_order_?existing_order_->status():"Новый",lines,assigned_employees());
}
