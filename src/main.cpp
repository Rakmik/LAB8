#include <exception>
#include <filesystem>
#include <iostream>

#include "CApiDemo.h"
#include "ConsoleOutput.h"
#include "Demos.h"
#include "TestData.h"

int main()
{
    setupConsole();

    std::cout << "Лабораторна робота 8. Варіант 6: Система керування чергою друку\n"
              << "User (користувач) 1 : N PrintJob (документ друку)\n";

    const std::string capiDb = "printqueue_capi.db";
    const std::string crudDb = "printqueue_crud.db";
    const std::string mainDb = "printqueue.db";
    const std::string noTxDb = "printqueue_no_tx.db";

    try
    {
        // 1. Сирий SQLite C API
        runCApiDemo(capiDb);

        // 2-4. Базові операції ORM, зв'язок 1:N, Repository (CRUD)
        std::filesystem::remove(crudDb);
        runOrmBasicDemo(crudDb);
        runRelationshipDemo(crudDb);
        runRepositoryDemo(crudDb);

        // 5-7. Запити на контрольованому наборі даних
        prepareTestData(mainDb);
        runQueryDemo(mainDb);
        runAggregateDemo(mainDb);
        runJoinDemo(mainDb);

        // 8. Транзакції: COMMIT, ROLLBACK, без транзакції
        runTransactionCommitDemo(mainDb);
        runTransactionRollbackDemo(mainDb);
        runWithoutTransactionDemo(noTxDb);
    }
    catch (const std::exception& ex)
    {
        std::cerr << "\nПомилка застосунку: " << ex.what() << '\n';
        return 1;
    }

    std::cout << "\nДемонстрацію завершено успішно.\n";
    return 0;
}
