#include "CateringManager.h"
#include "Appetizer.h"
#include "HotDish.h"
#include "Dessert.h"
#include "Drink.h"
#include "Salad.h"
#include "Bakery.h"
#include "SideDish.h"
#include "OrderException.h"
#include "NotFoundException.h"
#include "FileException.h"
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>

CateringManager::CateringManager() : next_order_id_(1) {}
const QVector<Service>& CateringManager::services() const { return services_; }
const QVector<std::shared_ptr<Food>>& CateringManager::foods() const { return foods_; }
const QVector<Client>& CateringManager::clients() const { return clients_; }
const QVector<Employee>& CateringManager::employees() const { return employees_; }
const QVector<Order>& CateringManager::orders() const { return orders_; }

void CateringManager::add_service(const Service& value) { services_.append(value); }
void CateringManager::add_food(const std::shared_ptr<Food>& value) { foods_.append(value); }
void CateringManager::add_client(const Client& value) { clients_.append(value); }
void CateringManager::add_employee(const Employee& value) { employees_.append(value); }

void CateringManager::remove_client(int id) {
    for (const auto& order : orders_)
        if (order.client_id() == id)
            throw OrderException("Нельзя удалить клиента: у него есть оформленные заказы.");
    for (int i = 0; i < clients_.size(); ++i)
        if (clients_[i].id() == id) { clients_.removeAt(i); return; }
    throw NotFoundException("Клиент не найден.");
}

void CateringManager::remove_employee(int id) {
    for (int i = 0; i < employees_.size(); ++i)
        if (employees_[i].id() == id) { employees_.removeAt(i); return; }
    throw NotFoundException("Сотрудник не найден.");
}

void CateringManager::add_order(const Order& value) {
    if (value.guest_count() < 1) throw OrderException("Количество гостей должно быть больше нуля");
    orders_.append(value);
    next_order_id_ = qMax(next_order_id_, value.id() + 1);
}

void CateringManager::update_order_status(int id, const QString& status) {
    for (auto& order : orders_)
        if (order.id() == id) { order.set_status(status); return; }
    throw NotFoundException("Заказ не найден");
}
void CateringManager::update_order(const Order& value) {
    for (auto& order : orders_) if (order.id() == value.id()) { order = value; return; }
    throw NotFoundException("Заказ не найден");
}
void CateringManager::remove_order(int id) {
    for (int i = 0; i < orders_.size(); ++i)
        if (orders_[i].id() == id) { orders_.removeAt(i); return; }
    throw NotFoundException("Заказ не найден");
}

void CateringManager::save(const QString& file_name) const {
    QJsonObject root;

    QJsonArray services;
    for (const auto& value : services_)
        services.append(QJsonObject{{"id", value.id()}, {"name", value.name()},
                                    {"description", value.description()}, {"price", value.price()},
                                    {"assigned_employees", QJsonArray::fromStringList(value.assigned_employees())}});
    root["services"] = services;

    QJsonArray foods;
    for (const auto& value : foods_)
        foods.append(QJsonObject{{"id", value->id()}, {"name", value->name()},
                                 {"category", value->category()}, {"price", value->price()}});
    root["foods"] = foods;

    QJsonArray clients;
    for (const auto& value : clients_)
        clients.append(QJsonObject{{"id", value.id()}, {"full_name", value.full_name()},
                                   {"phone", value.phone()}, {"email", value.email()}, {"login", value.login()}, {"password", value.password()},
                                   {"address", value.address()}, {"document", value.document()}, {"authority_basis", value.authority_basis()},
                                   {"organization", value.organization()}, {"unp", value.unp()}, {"okpo", value.okpo()},
                                   {"bank_account", value.bank_account()}, {"bank", value.bank()}, {"bik", value.bik()}});
    root["clients"] = clients;

    QJsonArray employees;
    for (const auto& value : employees_)
        employees.append(QJsonObject{{"id", value.id()}, {"full_name", value.full_name()},
                                     {"position", value.position()}, {"phone", value.phone()}});
    root["employees"] = employees;

    QJsonArray orders;
    for (const auto& value : orders_) {
        QJsonArray lines;
        for (const auto& line : value.lines())
            lines.append(QJsonObject{{"item_name", line.item_name},
                                     {"quantity", line.quantity},
                                     {"unit_price", line.unit_price}});
        orders.append(QJsonObject{
            {"id", value.id()}, {"client_id", value.client_id()},
            {"client_name", value.client_name()},
            {"event_date", value.event_date().toString(Qt::ISODate)},
            {"event_type", value.event_type()}, {"address", value.address()},
            {"guest_count", value.guest_count()}, {"status", value.status()},
            {"assigned_employees", QJsonArray::fromStringList(value.assigned_employees())}, {"lines", lines}
        });
    }
    root["orders"] = orders;

    QFile file(file_name);
    if (!file.open(QIODevice::WriteOnly))
        throw FileException("Не удалось сохранить файл данных");
    file.write(QJsonDocument(root).toJson(QJsonDocument::Indented));
}

void CateringManager::load(const QString& file_name) {
    QFile file(file_name);
    if (!file.exists()) { seed_demo_data(); return; }
    if (!file.open(QIODevice::ReadOnly))
        throw FileException("Не удалось открыть файл данных");

    QJsonParseError error;
    QJsonDocument document = QJsonDocument::fromJson(file.readAll(), &error);
    if (error.error != QJsonParseError::NoError || !document.isObject())
        throw FileException("Файл данных повреждён");

    QJsonObject root = document.object();
    services_.clear(); foods_.clear(); clients_.clear(); employees_.clear(); orders_.clear();

    bool has_equipment_rental = false;
    for (const auto& v : root["services"].toArray()) {
        auto o = v.toObject();
        const QString name = o["name"].toString();
        QString description = o["description"].toString();
        const double price = o["price"].toDouble();
        if (name.compare("Аренда посуды", Qt::CaseInsensitive) == 0)
            description = "Тариф за одного гостя; скидка при большом количестве гостей";
        if (name.compare("Аренда оборудования", Qt::CaseInsensitive) == 0)
            has_equipment_rental = true;
        QStringList assigned;
        for (const auto& employee : o["assigned_employees"].toArray()) assigned << employee.toString();
        services_.append(Service(o["id"].toInt(), name, description, price, assigned));
    }
    if (!has_equipment_rental) {
        int service_id = 1;
        for (const auto& service : services_) service_id = qMax(service_id, service.id() + 1);
        services_.append(Service(service_id, "Аренда оборудования",
            "Аренда оборудования рассчитывается на одного гостя; скидка при большом количестве гостей", 7.00));
    }

    for (const auto& v : root["foods"].toArray()) {
        auto o = v.toObject();
        const int id = o["id"].toInt();
        const QString name = o["name"].toString();
        const double price = o["price"].toDouble();
        const QString category = o["category"].toString();

        if (category == "Закуски")
            foods_.append(std::make_shared<Appetizer>(id, name, price));
        else if (category == "Горячие блюда")
            foods_.append(std::make_shared<HotDish>(id, name, price));
        else if (category == "Десерты") foods_.append(std::make_shared<Dessert>(id, name, price));
        else if (category == "Напитки") foods_.append(std::make_shared<Drink>(id, name, price));
        else if (category == "Салаты") foods_.append(std::make_shared<Salad>(id, name, price));
        else if (category == "Выпечка") foods_.append(std::make_shared<Bakery>(id, name, price));
        else foods_.append(std::make_shared<SideDish>(id, name, price));
    }

    for (const auto& v : root["clients"].toArray()) {
        auto o = v.toObject();
        clients_.append(Client(o["id"].toInt(), o["full_name"].toString(),
                                o["phone"].toString(), o["email"].toString(), o["login"].toString(), o["password"].toString(),
            o["address"].toString(), o["document"].toString(), o["authority_basis"].toString(),
            o["organization"].toString(), o["unp"].toString(), o["okpo"].toString(),
            o["bank_account"].toString(), o["bank"].toString(), o["bik"].toString()));
    }
    for (const auto& v : root["employees"].toArray()) {
        auto o = v.toObject();
        employees_.append(Employee(o["id"].toInt(), o["full_name"].toString(),
                                   o["position"].toString(), o["phone"].toString()));
    }

    const QList<Employee> default_staff = {
        Employee(20, "Романова Ольга Викторовна", "Официант", "+375 44 703-10-13"),
        Employee(21, "Бондарь Максим Сергеевич", "Официант", "+375 25 704-10-14"),
        Employee(22, "Лебедева Анастасия Павловна", "Бармен", "+375 29 705-10-15"),
        Employee(23, "Гончар Илья Андреевич", "Администратор мероприятия", "+375 33 706-10-16"),
        Employee(24, "Савицкая Виктория Романовна", "Координатор мероприятий", "+375 44 707-10-17"),
        Employee(25, "Фёдоров Никита Дмитриевич", "Водитель-экспедитор", "+375 25 708-10-18"),
        Employee(26, "Климов Денис Евгеньевич", "Мастер по установке оборудования", "+375 29 709-10-19"),
        Employee(27, "Орлова Елена Дмитриевна", "Кондитер", "+375 33 555-66-77"),
        Employee(28, "Мороз Андрей Сергеевич", "Повар", "+375 44 777-88-99")
    };
    for (const auto& candidate : default_staff) {
        bool exists = false;
        for (const auto& current : employees_)
            if (current.full_name() == candidate.full_name()) { exists = true; break; }
        if (!exists) employees_.append(candidate);
    }

    for (auto& service : services_) {
        if (!service.assigned_employees().isEmpty()) continue;
        QStringList required_roles;
        const QString service_name = service.name();
        if (service_name.contains("обслуж", Qt::CaseInsensitive)) required_roles << "Официант" << "Администратор мероприятия";
        if (service_name.contains("аренда посуды", Qt::CaseInsensitive)) required_roles << "Водитель-экспедитор";
        if (service_name.contains("аренда оборудования", Qt::CaseInsensitive)) required_roles << "Мастер по установке оборудования" << "Водитель-экспедитор";
        if (service_name.contains("бар", Qt::CaseInsensitive)) required_roles << "Бармен";
        if (service_name.contains("достав", Qt::CaseInsensitive)
            || service_name.contains("монтаж", Qt::CaseInsensitive)
            || service_name.contains("оборудован", Qt::CaseInsensitive))
            required_roles << "Мастер по установке оборудования" << "Водитель-экспедитор";
        for (const auto& employee : employees_) {
            for (const QString& role : required_roles) {
                if (employee.position().contains(role, Qt::CaseInsensitive)) {
                    const QString entry = employee.full_name() + " — " + employee.position();
                    if (!service.assigned_employees().contains(entry)) {
                        QStringList assigned = service.assigned_employees();
                        assigned << entry;
                        service.set_assigned_employees(assigned);
                    }
                    break;
                }
            }
        }
    }

    int next_food_id = 1;
    for (const auto& food : foods_) next_food_id = qMax(next_food_id, food->id() + 1);
    const QVector<QPair<QString, double>> extra_foods{
        {"Брускетта с томатами", 3.40}, {"Рулетики из баклажанов", 4.20},
        {"Сырная тарелка", 8.50}, {"Салат с курицей и овощами", 6.80},
        {"Салат с овощами и фетой", 6.20}, {"Лазанья", 9.40},
        {"Запечённая рыба", 12.50}, {"Свинина с картофелем", 10.80},
        {"Панна-котта", 4.80}, {"Шоколадный брауни", 4.60},
        {"Морс ягодный", 2.40}, {"Минеральная вода", 1.80},
        {"Домашний компот", 2.20}, {"Слойки с сыром", 3.10},
        {"Пирожки с мясом", 3.60}, {"Рис с овощами", 3.90},
        {"Овощи гриль", 5.20}
    };
    for (const auto& extra : extra_foods) {
        bool exists = false;
        for (const auto& food : foods_) if (food->name().compare(extra.first, Qt::CaseInsensitive) == 0) { exists = true; break; }
        if (exists) continue;
        const QString name = extra.first;
        if (name.contains("Салат")) foods_.append(std::make_shared<Salad>(next_food_id++, name, extra.second));
        else if (name.contains("Брускетта") || name.contains("Рулетики") || name.contains("Сырная")) foods_.append(std::make_shared<Appetizer>(next_food_id++, name, extra.second));
        else if (name.contains("Лазанья") || name.contains("рыба") || name.contains("Свинина")) foods_.append(std::make_shared<HotDish>(next_food_id++, name, extra.second));
        else if (name.contains("Панна") || name.contains("брауни")) foods_.append(std::make_shared<Dessert>(next_food_id++, name, extra.second));
        else if (name.contains("Морс") || name.contains("вода") || name.contains("компот")) foods_.append(std::make_shared<Drink>(next_food_id++, name, extra.second));
        else if (name.contains("Слойки") || name.contains("Пирожки")) foods_.append(std::make_shared<Bakery>(next_food_id++, name, extra.second));
        else foods_.append(std::make_shared<SideDish>(next_food_id++, name, extra.second));
    }

    int next_employee_id = 1;
    for (const auto& employee : employees_) next_employee_id = qMax(next_employee_id, employee.id() + 1);
    const QVector<Employee> extra_employees{
        Employee(next_employee_id++, "Васильев Артём Олегович", "Повар", "+375 29 701-10-11"),
        Employee(next_employee_id++, "Ковалёва Дарья Игоревна", "Повар холодного цеха", "+375 33 702-10-12"),
        Employee(next_employee_id++, "Романова Ольга Викторовна", "Официант", "+375 44 703-10-13"),
        Employee(next_employee_id++, "Бондарь Максим Сергеевич", "Официант", "+375 25 704-10-14"),
        Employee(next_employee_id++, "Лебедева Анастасия Павловна", "Бармен", "+375 29 705-10-15"),
        Employee(next_employee_id++, "Гончар Илья Андреевич", "Администратор мероприятия", "+375 33 706-10-16"),
        Employee(next_employee_id++, "Савицкая Виктория Романовна", "Координатор мероприятий", "+375 44 707-10-17"),
        Employee(next_employee_id++, "Фёдоров Никита Дмитриевич", "Водитель-экспедитор", "+375 25 708-10-18"),
        Employee(next_employee_id++, "Климов Денис Евгеньевич", "Мастер по установке оборудования", "+375 29 709-10-19"),
        Employee(next_employee_id++, "Мельникова Ирина Сергеевна", "Кондитер", "+375 33 710-10-20")
    };
    for (const auto& extra : extra_employees) {
        bool exists = false;
        for (const auto& employee : employees_) if (employee.full_name() == extra.full_name()) { exists = true; break; }
        if (!exists) employees_.append(extra);
    }

    next_order_id_ = 1;
    for (const auto& v : root["orders"].toArray()) {
        auto o = v.toObject();
        QVector<OrderLine> lines;
        for (const auto& line_value : o["lines"].toArray()) {
            auto line = line_value.toObject();
            lines.append({line["item_name"].toString(), line["quantity"].toInt(),
                          line["unit_price"].toDouble()});
        }
        add_order(Order(o["id"].toInt(), o["client_id"].toInt(),
                        o["client_name"].toString(),
                        QDate::fromString(o["event_date"].toString(), Qt::ISODate),
                        o["event_type"].toString(), o["address"].toString(),
                        o["guest_count"].toInt(), o["status"].toString(),
                        lines, o["assigned_employees"].toArray().isEmpty() ? QStringList{} : [&](){ QStringList x; for(const auto& e:o["assigned_employees"].toArray()) x<<e.toString(); return x; }()));
    }
}

void CateringManager::seed_demo_data() {
    services_ = {
        Service(1, "Обслуживание официантами", "Работа персонала на мероприятии", 280.00),
        Service(2, "Аренда посуды", "Тариф за одного гостя; скидка при большом количестве гостей", 5.00),
        Service(3, "Доставка и монтаж", "Доставка оборудования и оформление зоны", 120.00),
        Service(4, "Аренда оборудования", "Аренда оборудования рассчитывается на одного гостя; скидка при большом количестве гостей", 7.00)
    };

    foods_.clear();
    foods_.append(std::make_shared<Appetizer>(1, "Канапе с лососем", 4.50));
    foods_.append(std::make_shared<Appetizer>(2, "Тарталетка с сыром", 3.80));
    foods_.append(std::make_shared<HotDish>(3, "Мини-бургер", 6.50));
    foods_.append(std::make_shared<HotDish>(4, "Курица в сливочном соусе", 8.90));
    foods_.append(std::make_shared<Dessert>(5, "Чизкейк", 5.20));
    foods_.append(std::make_shared<Dessert>(6, "Фруктовая тарелка", 4.90));
    foods_.append(std::make_shared<Drink>(7, "Домашний лимонад", 3.50));
    foods_.append(std::make_shared<Salad>(8, "Салат Цезарь", 7.20));
    foods_.append(std::make_shared<Bakery>(9, "Мини-круассаны", 2.80));
    foods_.append(std::make_shared<SideDish>(10, "Картофель по-деревенски", 3.90));
    foods_.append(std::make_shared<Appetizer>(11, "Брускетта с томатами", 3.40));
    foods_.append(std::make_shared<Appetizer>(12, "Рулетики из баклажанов", 4.20));
    foods_.append(std::make_shared<Appetizer>(13, "Сырная тарелка", 8.50));
    foods_.append(std::make_shared<Salad>(14, "Салат с курицей и овощами", 6.80));
    foods_.append(std::make_shared<Salad>(15, "Салат с овощами и фетой", 6.20));
    foods_.append(std::make_shared<HotDish>(16, "Лазанья", 9.40));
    foods_.append(std::make_shared<HotDish>(17, "Запечённая рыба", 12.50));
    foods_.append(std::make_shared<HotDish>(18, "Свинина с картофелем", 10.80));
    foods_.append(std::make_shared<Dessert>(19, "Панна-котта", 4.80));
    foods_.append(std::make_shared<Dessert>(20, "Шоколадный брауни", 4.60));
    foods_.append(std::make_shared<Drink>(21, "Морс ягодный", 2.40));
    foods_.append(std::make_shared<Drink>(22, "Минеральная вода", 1.80));
    foods_.append(std::make_shared<Drink>(23, "Домашний компот", 2.20));
    foods_.append(std::make_shared<Bakery>(24, "Слойки с сыром", 3.10));
    foods_.append(std::make_shared<Bakery>(25, "Пирожки с мясом", 3.60));
    foods_.append(std::make_shared<SideDish>(26, "Рис с овощами", 3.90));
    foods_.append(std::make_shared<SideDish>(27, "Овощи гриль", 5.20));

    clients_ = {
        Client(1, "Иванов Иван Петрович", "+375 33 111-22-33", "ivanov@example.by", "client1", "186474c1f2c2f735a54c2cf82ee8e87f2a5cd30940e280029363fecedfc5328c"),
        Client(2, "Петрова Анна Сергеевна", "+375 29 222-33-44", "petrova@example.by", "client2", "7f92063f461ca1991c0f734dca11d2c98d30e14f08c0e5a7f8e631eca3bc1b52")
    };
    employees_ = {
        Employee(1, "Смирнов Алексей Викторович", "Менеджер", "+375 44 333-44-55"),
        Employee(2, "Кузнецова Мария Андреевна", "Шеф-повар", "+375 25 444-55-66"),
        Employee(3, "Орлова Елена Дмитриевна", "Кондитер", "+375 33 555-66-77"),
        Employee(4, "Соколов Павел Игоревич", "Мастер по установке оборудования", "+375 29 666-77-88"),
        Employee(5, "Мороз Андрей Сергеевич", "Повар", "+375 44 777-88-99"),
        Employee(6, "Васильев Артём Олегович", "Повар", "+375 29 701-10-11"),
        Employee(7, "Ковалёва Дарья Игоревна", "Повар холодного цеха", "+375 33 702-10-12"),
        Employee(8, "Романова Ольга Викторовна", "Официант", "+375 44 703-10-13"),
        Employee(9, "Бондарь Максим Сергеевич", "Официант", "+375 25 704-10-14"),
        Employee(10, "Лебедева Анастасия Павловна", "Бармен", "+375 29 705-10-15"),
        Employee(11, "Гончар Илья Андреевич", "Администратор мероприятия", "+375 33 706-10-16"),
        Employee(12, "Савицкая Виктория Романовна", "Координатор мероприятий", "+375 44 707-10-17"),
        Employee(13, "Фёдоров Никита Дмитриевич", "Водитель-экспедитор", "+375 25 708-10-18"),
        Employee(14, "Климов Денис Евгеньевич", "Мастер по установке оборудования", "+375 29 709-10-19"),
        Employee(15, "Мельникова Ирина Сергеевна", "Кондитер", "+375 33 710-10-20")
    };
}
