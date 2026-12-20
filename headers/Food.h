#pragma once
#include <QString>

// Общий базовый класс для всех блюд меню.
class Food {
protected:
    int id_;
    QString name_;
    double price_;

public:
    Food(int id = 0, const QString& name = {}, double price = 0.0);
    virtual ~Food() = default;

    int id() const;
    QString name() const;
    double price() const;

    virtual QString category() const = 0;
};
