#pragma once
#include <system_error>
#include <cerrno>
#include <utility>
#include <string>

template<typename T>
T check(T return_value, const std::string& label) {
    if (return_value == -1) {
        throw std::system_error(errno, std::generic_category(), label);
    }
    return return_value;
}