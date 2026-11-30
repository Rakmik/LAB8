#pragma once

#include <string>

// Основна сутність (1): користувач системи друку.
struct User
{
    int id = 0;                 // PK, генерується SQLite
    std::string login;          // обліковий запис
    std::string fullName;       // ПІБ
    std::string department;     // підрозділ
    int pageQuota = 0;          // залишок квоти сторінок (CHECK >= 0)
    std::string registeredAt;   // дата реєстрації (YYYY-MM-DD)
};
