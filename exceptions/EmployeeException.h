#pragma once

#include "CateringException.h"

class EmployeeException : public CateringException {
public:
    explicit EmployeeException(const std::string& message)
        : CateringException(message) {}
};
