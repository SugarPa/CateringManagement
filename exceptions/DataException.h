#pragma once

#include "CateringException.h"

class DataException : public CateringException {
public:
    explicit DataException(const std::string& message)
        : CateringException(message) {}
};
