#pragma once

#include "CateringException.h"

class ServiceException : public CateringException {
public:
    explicit ServiceException(const std::string& message)
        : CateringException(message) {}
};
