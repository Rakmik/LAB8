#include "SQLiteUserRepository.h"

using namespace sqlite_orm;

SQLiteUserRepository::SQLiteUserRepository(const std::string& databaseFile)
    : storage_(createStorage(databaseFile))
{
    configureStorage(storage_);
}

int SQLiteUserRepository::add(const User& user)
{
    return storage_.insert(user);
}

std::optional<User> SQLiteUserRepository::findById(int id)
{
    return storage_.get_optional<User>(id);
}

std::vector<User> SQLiteUserRepository::findAll()
{
    return storage_.get_all<User>(order_by(&User::id));
}

std::vector<User> SQLiteUserRepository::findByDepartment(const std::string& department)
{
    return storage_.get_all<User>(
        where(c(&User::department) == department),
        order_by(&User::fullName));
}

bool SQLiteUserRepository::update(const User& user)
{
    if (!storage_.get_optional<User>(user.id))
    {
        return false; // запису немає — це не помилка БД
    }
    storage_.update(user);
    return true;
}

bool SQLiteUserRepository::remove(int id)
{
    if (!storage_.get_optional<User>(id))
    {
        return false;
    }
    // Якщо в користувача є документи друку, SQLite відхилить видалення
    // через FOREIGN KEY — виняток передається викликачу.
    storage_.remove<User>(id);
    return true;
}
