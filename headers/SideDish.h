#pragma once
#include "Food.h"
class SideDish : public Food {
public:
    SideDish(int id = 0, const QString& name = {}, double price = 0.0) : Food(id, name, price) {}
    QString category() const override { return "Гарниры"; }
};
