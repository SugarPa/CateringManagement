#pragma once

#include "CateringException.h"

class DishException : public CateringException {
public:
    explicit DishException(const std::string& message)
        : CateringException(message) {}
};
