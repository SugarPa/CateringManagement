#pragma once
#include "Food.h"

class HotDish : public Food {
public:
    HotDish(int id = 0, const QString& name = {}, double price = 0.0)
        : Food(id, name, price) {}
    QString category() const override { return "Горячие блюда"; }
};
