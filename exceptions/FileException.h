#pragma once

#include "DataException.h"

class FileException : public DataException {
public:
    explicit FileException(const std::string& message)
        : DataException(message) {}
};
