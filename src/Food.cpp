#include "Food.h"
#include "ValidationException.h"

Food::Food(int id, const QString& name, double price)
    : id_(id), name_(name), price_(price) {
    if (price < 0) throw ValidationException("Цена блюда не может быть отрицательной");
}
int Food::id() const { return id_; }
QString Food::name() const { return name_; }
double Food::price() const { return price_; }
