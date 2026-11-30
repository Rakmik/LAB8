#pragma once

#include <string>

#include "Database.h"
#include "IUserRepository.h"

// Реалізація репозиторію користувачів засобами sqlite_orm.
class SQLiteUserRepository : public IUserRepository
{
public:
    explicit SQLiteUserRepository(const std::string& databaseFile);

    int add(const User& user) override;
    std::optional<User> findById(int id) override;
    std::vector<User> findAll() override;
    std::vector<User> findByDepartment(const std::string& department) override;
    bool update(const User& user) override;
    bool remove(int id) override;

private:
    Storage storage_;
};
