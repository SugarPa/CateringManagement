#pragma once

#include "CateringException.h"

class NotFoundException : public CateringException {
public:
    explicit NotFoundException(const std::string& message)
        : CateringException(message) {}
};
