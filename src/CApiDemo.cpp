#include "CApiDemo.h"

#include <filesystem>
#include <iostream>
#include <memory>
#include <optional>
#include <stdexcept>
#include <string>

#include <sqlite3.h>

#include "ConsoleOutput.h"
#include "User.h"

namespace
{
    // RAII-обгортки над ресурсами SQLite C API.
    struct DbCloser
    {
        void operator()(sqlite3* db) const { sqlite3_close(db); }
    };
    struct StmtFinalizer
    {
        void operator()(sqlite3_stmt* stmt) const { sqlite3_finalize(stmt); }
    };

    using DbHandle = std::unique_ptr<sqlite3, DbCloser>;
    using StmtHandle = std::unique_ptr<sqlite3_stmt, StmtFinalizer>;

    void check(int rc, sqlite3* db, int expected = SQLITE_OK)
    {
        if (rc != expected)
        {
            throw std::runtime_error(sqlite3_errmsg(db));
        }
    }

    StmtHandle prepare(sqlite3* db, const char* sql)
    {
        sqlite3_stmt* raw = nullptr;
        check(sqlite3_prepare_v2(db, sql, -1, &raw, nullptr), db);
        return StmtHandle(raw);
    }

    void createTable(sqlite3* db)
    {
        const char* sql = R"(
            CREATE TABLE IF NOT EXISTS User (
                id           INTEGER PRIMARY KEY AUTOINCREMENT,
                login        TEXT    NOT NULL UNIQUE,
                fullName     TEXT    NOT NULL,
                department   TEXT    NOT NULL,
                pageQuota    INTEGER NOT NULL CHECK (pageQuota >= 0),
                registeredAt TEXT    NOT NULL
            );
        )";

        char* errorMessage = nullptr;
        int rc = sqlite3_exec(db, sql, nullptr, nullptr, &errorMessage);
        if (rc != SQLITE_OK)
        {
            std::string error = errorMessage ? errorMessage : "Unknown error";
            sqlite3_free(errorMessage);
            throw std::runtime_error(error);
        }
    }

    int insertUser(sqlite3* db, const User& user)
    {
        auto stmt = prepare(db, R"(
            INSERT INTO User (login, fullName, department, pageQuota, registeredAt)
            VALUES (?, ?, ?, ?, ?);
        )");

        check(sqlite3_bind_text(stmt.get(), 1, user.login.c_str(), -1, SQLITE_TRANSIENT), db);
        check(sqlite3_bind_text(stmt.get(), 2, user.fullName.c_str(), -1, SQLITE_TRANSIENT), db);
        check(sqlite3_bind_text(stmt.get(), 3, user.department.c_str(), -1, SQLITE_TRANSIENT), db);
        check(sqlite3_bind_int(stmt.get(), 4, user.pageQuota), db);
        check(sqlite3_bind_text(stmt.get(), 5, user.registeredAt.c_str(), -1, SQLITE_TRANSIENT), db);

        check(sqlite3_step(stmt.get()), db, SQLITE_DONE);

        return static_cast<int>(sqlite3_last_insert_rowid(db));
    }

    std::string columnText(sqlite3_stmt* stmt, int column)
    {
        const unsigned char* text = sqlite3_column_text(stmt, column);
        return text ? reinterpret_cast<const char*>(text) : "";
    }

    std::optional<User> findUserById(sqlite3* db, int id)
    {
        auto stmt = prepare(db, R"(
            SELECT id, login, fullName, department, pageQuota, registeredAt
            FROM User
            WHERE id = ?;
        )");

        check(sqlite3_bind_int(stmt.get(), 1, id), db);

        int rc = sqlite3_step(stmt.get());
        if (rc == SQLITE_ROW)
        {
            User user;
            user.id = sqlite3_column_int(stmt.get(), 0);
            user.login = columnText(stmt.get(), 1);
            user.fullName = columnText(stmt.get(), 2);
            user.department = columnText(stmt.get(), 3);
            user.pageQuota = sqlite3_column_int(stmt.get(), 4);
            user.registeredAt = columnText(stmt.get(), 5);
            return user;
        }

        check(rc, db, SQLITE_DONE);
        return std::nullopt;
    }
}

void runCApiDemo(const std::string& databaseFile)
{
    printHeader("1. SQLite C API (без ORM)");

    std::filesystem::remove(databaseFile);

    sqlite3* rawDb = nullptr;
    int rc = sqlite3_open(databaseFile.c_str(), &rawDb);
    DbHandle db(rawDb);
    if (rc != SQLITE_OK)
    {
        throw std::runtime_error(std::string("Cannot open database: ") + sqlite3_errmsg(rawDb));
    }

    std::cout << "SQLite version: " << sqlite3_libversion() << '\n';
    std::cout << "База даних " << databaseFile << " відкрита\n";

    createTable(db.get());
    std::cout << "Таблицю User створено (CREATE TABLE IF NOT EXISTS)\n";

    User user{0, "o.lysenko", "Oksana Lysenko", "Finance", 400, "2026-11-01"};
    int id = insertUser(db.get(), user);
    std::cout << "INSERT через sqlite3_prepare_v2/bind/step, новий ID: " << id << '\n';

    if (auto found = findUserById(db.get(), id))
    {
        std::cout << "SELECT за ID -> знайдено:\n";
        printUserTableHeader();
        printUser(*found);
    }

    auto missing = findUserById(db.get(), 999);
    std::cout << "SELECT за ID 999 -> " << (missing ? "знайдено" : "запис відсутній (std::nullopt)") << '\n';

    try
    {
        insertUser(db.get(), user); // той самий login -> порушення UNIQUE
    }
    catch (const std::exception& ex)
    {
        std::cout << "Повторний INSERT з тим самим login відхилено: " << ex.what() << '\n';
    }
}
