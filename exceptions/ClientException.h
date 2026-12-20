#pragma once

#include "CateringException.h"

class ClientException : public CateringException {
public:
    explicit ClientException(const std::string& message)
        : CateringException(message) {}
};
