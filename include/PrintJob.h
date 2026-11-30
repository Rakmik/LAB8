#pragma once

#include <string>

// Залежна сутність (N): документ друку, поставлений користувачем у чергу.
struct PrintJob
{
    int id = 0;                 // PK, генерується SQLite
    int userId = 0;             // FK -> User.id
    std::string fileName;       // назва документа
    std::string printerName;    // принтер
    int pages = 0;              // кількість сторінок документа (CHECK > 0)
    int copies = 1;             // кількість копій (CHECK 1..99)
    int priority = 3;           // пріоритет у черзі (CHECK 1..5)
    std::string status;         // queued | printing | printed | failed | cancelled
    std::string submittedAt;    // час постановки в чергу (YYYY-MM-DD HH:MM)
};
