#pragma once

#include "CateringException.h"

class ValidationException : public CateringException {
public:
    explicit ValidationException(const std::string& message)
        : CateringException(message) {}
};
