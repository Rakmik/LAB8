#pragma once

#include <string>
#include <type_traits>

#include "PrintJob.h"
#include "User.h"

// Налаштування консолі Windows на UTF-8 і дублювання виводу в run_output.txt.
void setupConsole();

void printHeader(const std::string& title);
void printSubHeader(const std::string& title);

void printUserTableHeader();
void printUser(const User& user);

void printJobTableHeader();
void printJob(const PrintJob& job);

// Значення агрегату: число або значення, що може бути NULL
// (std::optional / std::unique_ptr залежно від версії sqlite_orm).
template <class T>
double valueOrZero(const T& value)
{
    if constexpr (std::is_arithmetic_v<T>)
    {
        return static_cast<double>(value);
    }
    else
    {
        return value ? static_cast<double>(*value) : 0.0;
    }
}
