#pragma once

#include "Database.h"

// Результат постановки документа в чергу.
struct SubmitResult
{
    int jobId = 0;
    int pagesCharged = 0;       // списано сторінок з квоти
    int quotaLeft = 0;          // залишок квоти після операції
};

// Прикладний сервіс черги друку.
class PrintQueueService
{
public:
    explicit PrintQueueService(Storage& storage);

    // Транзакція: постановка документа в чергу друку.
    //   1) списання сторінок (pages * copies) з квоти користувача (UPDATE User);
    //   2) додавання документа в чергу (INSERT PrintJob).
    // Або обидві зміни зберігаються (COMMIT), або жодна (ROLLBACK).
    SubmitResult submitJob(int userId, PrintJob job);

    // Ті самі дві операції БЕЗ явної транзакції (для порівняння).
    SubmitResult submitJobWithoutTransaction(int userId, PrintJob job);

private:
    SubmitResult chargeAndEnqueue(int userId, PrintJob& job);

    Storage& storage_;
};
