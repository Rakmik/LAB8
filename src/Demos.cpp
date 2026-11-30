#include "Demos.h"

#include <filesystem>
#include <iostream>

#include "ConsoleOutput.h"
#include "Database.h"
#include "PrintQueueService.h"
#include "SQLiteUserRepository.h"

using namespace sqlite_orm;

// ---------------------------------------------------------------------------
// 2. Базові операції ORM: ті самі INSERT і SELECT, що й через C API
// ---------------------------------------------------------------------------
void runOrmBasicDemo(const std::string& databaseFile)
{
    printHeader("2. ORM sqlite_orm: insert() і get_optional()");

    auto storage = createStorage(databaseFile);
    configureStorage(storage);

    User user{0, "o.lysenko", "Oksana Lysenko", "Finance", 400, "2026-11-01"};
    int id = storage.insert(user);
    std::cout << "storage.insert() повернув ID: " << id << '\n';

    if (auto found = storage.get_optional<User>(id))
    {
        std::cout << "storage.get_optional<User>(" << id << ") -> знайдено:\n";
        printUserTableHeader();
        printUser(*found);
    }

    auto missing = storage.get_optional<User>(999);
    std::cout << "get_optional(999) -> " << (missing ? "знайдено" : "запис відсутній") << '\n';
}

// ---------------------------------------------------------------------------
// 3. Зв'язок 1:N і перевірка обмежень
// ---------------------------------------------------------------------------
void runRelationshipDemo(const std::string& databaseFile)
{
    printHeader("3. Зв'язок 1:N User -> PrintJob");

    auto storage = createStorage(databaseFile);
    configureStorage(storage);

    User user{0, "v.tkachenko", "Viktor Tkachenko", "Logistics", 250, "2026-11-01"};
    int userId = storage.insert(user);
    std::cout << "Додано користувача, ID: " << userId << '\n';

    storage.insert(PrintJob{0, userId, "waybill_0112.pdf", "HP-LaserJet-1", 2, 3, 3, "printed", "2026-11-01 10:05"});
    storage.insert(PrintJob{0, userId, "stock_list.xlsx",  "Canon-iR-2",    14, 1, 2, "queued",  "2026-11-01 10:20"});

    printSubHeader("Документи користувача (WHERE userId = " + std::to_string(userId) + ")");
    printJobTableHeader();
    for (const auto& job : storage.get_all<PrintJob>(where(c(&PrintJob::userId) == userId)))
    {
        printJob(job);
    }

    printSubHeader("Перевірка FOREIGN KEY: документ неіснуючого користувача (userId = -1)");
    try
    {
        storage.insert(PrintJob{0, -1, "ghost.pdf", "HP-LaserJet-1", 1, 1, 3, "queued", "2026-11-01 10:30"});
        std::cout << "Неочікувано: запис додано\n";
    }
    catch (const std::exception& ex)
    {
        std::cout << "Вставку відхилено: " << ex.what() << '\n';
    }

    printSubHeader("Перевірка CHECK: кількість сторінок 0");
    try
    {
        storage.insert(PrintJob{0, userId, "empty.pdf", "HP-LaserJet-1", 0, 1, 3, "queued", "2026-11-01 10:35"});
        std::cout << "Неочікувано: запис додано\n";
    }
    catch (const std::exception& ex)
    {
        std::cout << "Вставку відхилено: " << ex.what() << '\n';
    }
}

// ---------------------------------------------------------------------------
// 4. Repository: CRUD через інтерфейс
// ---------------------------------------------------------------------------
void runRepositoryDemo(const std::string& databaseFile)
{
    printHeader("4. Repository: CRUD через IUserRepository");

    SQLiteUserRepository sqliteRepository(databaseFile);
    IUserRepository& repository = sqliteRepository;

    printSubHeader("CREATE");
    User user{0, "n.hrytsenko", "Natalia Hrytsenko", "Legal", 400, "2026-11-02"};
    int id = repository.add(user);
    std::cout << "Додано користувача, ID: " << id << '\n';

    printSubHeader("READ (findById)");
    auto found = repository.findById(id);
    if (found)
    {
        printUserTableHeader();
        printUser(*found);
    }

    printSubHeader("UPDATE (department: Legal -> Finance, pageQuota: 400 -> 600)");
    if (found)
    {
        found->department = "Finance";
        found->pageQuota = 600;
        std::cout << "update() -> " << std::boolalpha << repository.update(*found) << '\n';
        printUserTableHeader();
        printUser(*repository.findById(id));
    }
    User ghost{777, "ghost", "Ghost User", "-", 0, "2026-11-02"};
    std::cout << "update() неіснуючого запису (ID 777) -> " << repository.update(ghost) << '\n';

    printSubHeader("READ ALL (findAll)");
    printUserTableHeader();
    for (const auto& item : repository.findAll())
    {
        printUser(item);
    }

    printSubHeader("READ (findByDepartment = \"Finance\")");
    printUserTableHeader();
    for (const auto& item : repository.findByDepartment("Finance"))
    {
        printUser(item);
    }

    printSubHeader("DELETE");
    std::cout << "remove(" << id << ") -> " << repository.remove(id) << '\n';
    std::cout << "Запис існує після видалення: " << repository.findById(id).has_value() << '\n';
    std::cout << "remove(777) неіснуючого -> " << repository.remove(777) << '\n';

    // Користувач "Viktor Tkachenko" має документи -> FOREIGN KEY не дозволить видалення
    auto logistics = repository.findByDepartment("Logistics");
    if (!logistics.empty())
    {
        try
        {
            repository.remove(logistics.front().id);
            std::cout << "Неочікувано: користувача з документами видалено\n";
        }
        catch (const std::exception& ex)
        {
            std::cout << "remove(" << logistics.front().id << ") користувача з документами відхилено: "
                      << ex.what() << '\n';
        }
    }
    std::cout << std::noboolalpha;
}

// ---------------------------------------------------------------------------
// 5. Фільтрація, сортування, обмеження кількості
// ---------------------------------------------------------------------------
void runQueryDemo(const std::string& databaseFile)
{
    printHeader("5. Запити: фільтрація, сортування, LIMIT");

    auto storage = createStorage(databaseFile);
    configureStorage(storage);

    printSubHeader("5.1 Поточна черга друку (WHERE status = 'queued' ORDER BY priority DESC, submittedAt)");
    printJobTableHeader();
    for (const auto& j : storage.get_all<PrintJob>(
             where(c(&PrintJob::status) == "queued"),
             multi_order_by(order_by(&PrintJob::priority).desc(),
                            order_by(&PrintJob::submittedAt).asc())))
    {
        printJob(j);
    }

    printSubHeader("5.2 Користувачі за залишком квоти (ORDER BY pageQuota DESC, fullName)");
    printUserTableHeader();
    for (const auto& u : storage.get_all<User>(
             multi_order_by(order_by(&User::pageQuota).desc(), order_by(&User::fullName).asc())))
    {
        printUser(u);
    }

    printSubHeader("5.3 Три найбільші документи за кількістю сторінок (ORDER BY pages DESC LIMIT 3)");
    printJobTableHeader();
    for (const auto& j : storage.get_all<PrintJob>(order_by(&PrintJob::pages).desc(), limit(3)))
    {
        printJob(j);
    }

    printSubHeader("5.4 Термінові активні завдання (priority >= 4 AND status IN queued/printing)");
    printJobTableHeader();
    for (const auto& j : storage.get_all<PrintJob>(
             where(c(&PrintJob::priority) >= 4 and
                   (c(&PrintJob::status) == "queued" or c(&PrintJob::status) == "printing")),
             order_by(&PrintJob::submittedAt)))
    {
        printJob(j);
    }
}

// ---------------------------------------------------------------------------
// 6. Агрегатні запити та групування
// ---------------------------------------------------------------------------
void runAggregateDemo(const std::string& databaseFile)
{
    printHeader("6. Агрегатні функції та GROUP BY");

    auto storage = createStorage(databaseFile);
    configureStorage(storage);

    std::cout << "COUNT(*) документів друку:              " << storage.count<PrintJob>() << '\n';
    std::cout << "TOTAL(pages) сторінок у документах:     " << storage.total(&PrintJob::pages) << '\n';
    std::cout << "AVG(pages) надрукованих документів:     "
              << valueOrZero(storage.avg(&PrintJob::pages, where(c(&PrintJob::status) == "printed"))) << '\n';
    std::cout << "MAX(copies) у одному документі:         " << valueOrZero(storage.max(&PrintJob::copies)) << '\n';
    std::cout << "TOTAL(pageQuota) залишок квот:          " << storage.total(&User::pageQuota) << '\n';

    printSubHeader("6.1 Кількість документів за статусом (GROUP BY status)");
    auto byStatus = storage.select(
        columns(&PrintJob::status, count(&PrintJob::id)),
        group_by(&PrintJob::status),
        order_by(&PrintJob::status));
    for (const auto& [status, cnt] : byStatus)
    {
        std::cout << status << ": " << cnt << '\n';
    }

    printSubHeader("6.2 Навантаження принтерів: документів і сторінок (GROUP BY printerName)");
    auto byPrinter = storage.select(
        columns(&PrintJob::printerName, count(&PrintJob::id), sum(&PrintJob::pages), avg(&PrintJob::pages)),
        group_by(&PrintJob::printerName),
        order_by(&PrintJob::printerName));
    for (const auto& [printer, cnt, totalPages, avgPages] : byPrinter)
    {
        std::cout << printer << ": " << cnt << " док., сторінок " << valueOrZero(totalPages)
                  << ", у середньому " << valueOrZero(avgPages) << '\n';
    }

    printSubHeader("6.3 Користувачі з 3 і більше документами (GROUP BY userId HAVING COUNT >= 3)");
    auto activeUsers = storage.select(
        columns(&PrintJob::userId, count(&PrintJob::id)),
        group_by(&PrintJob::userId).having(greater_or_equal(count(&PrintJob::id), 3)));
    for (const auto& [userId, cnt] : activeUsers)
    {
        std::cout << "Користувач ID " << userId << ": " << cnt << " документів\n";
    }
}

// ---------------------------------------------------------------------------
// 7. Об'єднання таблиць (INNER JOIN)
// ---------------------------------------------------------------------------
void runJoinDemo(const std::string& databaseFile)
{
    printHeader("7. Об'єднання таблиць INNER JOIN");

    auto storage = createStorage(databaseFile);
    configureStorage(storage);

    printSubHeader("7.1 Документи, що не надрукувалися, з ПІБ користувача (JOIN + WHERE status = 'failed')");
    auto failed = storage.select(
        columns(&User::fullName, &User::department, &PrintJob::fileName, &PrintJob::printerName),
        inner_join<PrintJob>(on(c(&User::id) == &PrintJob::userId)),
        where(c(&PrintJob::status) == "failed"),
        order_by(&PrintJob::submittedAt));
    for (const auto& [fullName, department, fileName, printer] : failed)
    {
        std::cout << fullName << " (" << department << ") | " << fileName << " | " << printer << '\n';
    }

    printSubHeader("7.2 Зведення по підрозділах: документів і сторінок (JOIN + GROUP BY department)");
    auto byDepartment = storage.select(
        columns(&User::department, count(&PrintJob::id), sum(&PrintJob::pages)),
        inner_join<PrintJob>(on(c(&User::id) == &PrintJob::userId)),
        group_by(&User::department),
        order_by(&User::department));
    for (const auto& [department, cnt, totalPages] : byDepartment)
    {
        std::cout << department << " | документів: " << cnt
                  << " | сторінок: " << valueOrZero(totalPages) << '\n';
    }
}

// ---------------------------------------------------------------------------
// 8. Транзакції
// ---------------------------------------------------------------------------
namespace
{
    void printState(Storage& storage, int userId, const std::string& label)
    {
        auto user = storage.get<User>(userId);
        std::cout << label << ": квота " << user.login << " = " << user.pageQuota
                  << ", PrintJob = " << storage.count<PrintJob>() << '\n';
    }

    int findUserId(Storage& storage, const std::string& login)
    {
        auto users = storage.get_all<User>(where(c(&User::login) == login));
        return users.empty() ? 0 : users.front().id;
    }
}

void runTransactionCommitDemo(const std::string& databaseFile)
{
    printHeader("8.1 Транзакція: постановка документа в чергу зі списанням квоти (COMMIT)");

    auto storage = createStorage(databaseFile);
    configureStorage(storage);
    PrintQueueService service(storage);

    int userId = findUserId(storage, "a.bondar");
    printState(storage, userId, "До транзакції   ");

    auto result = service.submitJob(
        userId, PrintJob{0, 0, "staff_schedule.pdf", "HP-LaserJet-1", 10, 3, 3, "", "2026-11-26 09:00"});

    std::cout << "COMMIT виконано: документ ID " << result.jobId
              << ", списано сторінок " << result.pagesCharged << '\n';
    printState(storage, userId, "Після транзакції");

    printJobTableHeader();
    printJob(storage.get<PrintJob>(result.jobId));
}

void runTransactionRollbackDemo(const std::string& databaseFile)
{
    printHeader("8.2 Транзакція з помилкою в другій операції (ROLLBACK)");

    auto storage = createStorage(databaseFile);
    configureStorage(storage);
    PrintQueueService service(storage);

    int userId = findUserId(storage, "a.bondar");
    printState(storage, userId, "До транзакції   ");

    try
    {
        // Друга операція навмисно порушує CHECK (priority 1..5)
        service.submitJob(
            userId, PrintJob{0, 0, "broken_job.pdf", "HP-LaserJet-1", 30, 2, 99, "", "2026-11-26 09:30"});
        std::cout << "Неочікувано: транзакцію підтверджено\n";
    }
    catch (const std::exception& ex)
    {
        std::cout << "Помилка другої операції: " << ex.what() << '\n';
        std::cout << "Транзакцію скасовано (ROLLBACK)\n";
    }

    printState(storage, userId, "Після транзакції");
    auto broken = storage.get_all<PrintJob>(where(c(&PrintJob::fileName) == "broken_job.pdf"));
    std::cout << "Документ \"broken_job.pdf\" у черзі: " << std::boolalpha << !broken.empty()
              << std::noboolalpha << '\n';
}

void runWithoutTransactionDemo(const std::string& databaseFile)
{
    printHeader("8.3 Ті самі операції БЕЗ явної транзакції");

    std::filesystem::remove(databaseFile);
    auto storage = createStorage(databaseFile);
    configureStorage(storage);
    PrintQueueService service(storage);

    int userId = storage.insert(User{0, "a.bondar", "Andrii Bondar", "HR", 270, "2026-10-01"});
    printState(storage, userId, "До операцій     ");

    try
    {
        service.submitJobWithoutTransaction(
            userId, PrintJob{0, 0, "broken_job.pdf", "HP-LaserJet-1", 30, 2, 99, "", "2026-11-26 09:30"});
    }
    catch (const std::exception& ex)
    {
        std::cout << "Помилка другої операції: " << ex.what() << '\n';
    }

    printState(storage, userId, "Після операцій  ");
    auto broken = storage.get_all<PrintJob>(where(c(&PrintJob::fileName) == "broken_job.pdf"));
    std::cout << "Документ \"broken_job.pdf\" у черзі: " << std::boolalpha << !broken.empty()
              << std::noboolalpha << '\n';
    std::cout << "Наслідок: 60 сторінок списано з квоти, але документ у чергу не потрапив "
                 "(неузгоджений стан)\n";
}
