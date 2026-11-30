#include "PrintQueueService.h"

#include <stdexcept>

PrintQueueService::PrintQueueService(Storage& storage)
    : storage_(storage)
{
}

SubmitResult PrintQueueService::chargeAndEnqueue(int userId, PrintJob& job)
{
    SubmitResult result;

    auto user = storage_.get_optional<User>(userId);
    if (!user)
    {
        throw std::runtime_error("User not found: " + std::to_string(userId));
    }

    // Операція 1: списання сторінок з квоти користувача.
    // Якщо квоти не вистачає, спрацює CHECK (pageQuota >= 0).
    result.pagesCharged = job.pages * job.copies;
    user->pageQuota -= result.pagesCharged;
    storage_.update(*user);

    // Операція 2: постановка документа в чергу друку.
    job.userId = userId;
    job.status = "queued";
    result.jobId = storage_.insert(job);

    result.quotaLeft = user->pageQuota;
    return result;
}

SubmitResult PrintQueueService::submitJob(int userId, PrintJob job)
{
    // BEGIN TRANSACTION. Об'єкт guard реалізує RAII: якщо commit() не викликано
    // (наприклад, друга операція згенерувала виняток), деструктор виконає ROLLBACK.
    auto guard = storage_.transaction_guard();

    SubmitResult result = chargeAndEnqueue(userId, job);

    guard.commit(); // COMMIT
    return result;
}

SubmitResult PrintQueueService::submitJobWithoutTransaction(int userId, PrintJob job)
{
    // Кожна команда — окрема автоматична транзакція SQLite (autocommit)
    return chargeAndEnqueue(userId, job);
}
