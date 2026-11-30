#pragma once

#include <string>

#include <sqlite_orm/sqlite_orm.h>

#include "PrintJob.h"
#include "User.h"

// Опис ORM-відображення: структури C++ <-> таблиці SQLite.
inline auto createStorage(const std::string& filename)
{
    using namespace sqlite_orm;

    return make_storage(
        filename,

        // Таблиця користувачів (основна сутність)
        make_table(
            "User",
            make_column("id", &User::id, primary_key().autoincrement()),
            make_column("login", &User::login, unique(), not_null()),
            make_column("fullName", &User::fullName, not_null()),
            make_column("department", &User::department, not_null()),
            make_column("pageQuota", &User::pageQuota, not_null()),
            make_column("registeredAt", &User::registeredAt, not_null()),

            check(c(&User::pageQuota) >= 0)
        ),

        // Таблиця документів друку (залежна сутність)
        make_table(
            "PrintJob",
            make_column("id", &PrintJob::id, primary_key().autoincrement()),
            make_column("userId", &PrintJob::userId, not_null()),
            make_column("fileName", &PrintJob::fileName, not_null()),
            make_column("printerName", &PrintJob::printerName, not_null()),
            make_column("pages", &PrintJob::pages, not_null()),
            make_column("copies", &PrintJob::copies, not_null()),
            make_column("priority", &PrintJob::priority, not_null()),
            make_column("status", &PrintJob::status, not_null()),
            make_column("submittedAt", &PrintJob::submittedAt, not_null()),

            foreign_key(&PrintJob::userId).references(&User::id),
            check(c(&PrintJob::pages) > 0),
            check(c(&PrintJob::copies) >= 1 and c(&PrintJob::copies) <= 99),
            check(c(&PrintJob::priority) >= 1 and c(&PrintJob::priority) <= 5)
        )
    );
}

using Storage = decltype(createStorage(""));

// Налаштовує сховище: вмикає перевірку зовнішніх ключів (PRAGMA foreign_keys)
// для кожного з'єднання, тримає з'єднання відкритим і синхронізує схему.
void configureStorage(Storage& storage);
