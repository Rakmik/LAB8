#include "Database.h"

#include <stdexcept>

void configureStorage(Storage& storage)
{
    storage.on_open = [](sqlite3* db)
    {
        if (sqlite3_exec(db, "PRAGMA foreign_keys = ON;", nullptr, nullptr, nullptr) != SQLITE_OK)
        {
            throw std::runtime_error("Cannot enable foreign key constraints");
        }
    };

    storage.open_forever();
    storage.sync_schema();
}
