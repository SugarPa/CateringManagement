#pragma once

#include "CateringException.h"

class OrderException : public CateringException {
public:
    explicit OrderException(const std::string& message)
        : CateringException(message) {}
};
