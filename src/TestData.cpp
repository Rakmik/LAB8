#include "TestData.h"

#include <filesystem>
#include <iostream>
#include <vector>

#include "Database.h"

void prepareTestData(const std::string& databaseFile)
{
    // Демонстраційна база щоразу створюється заново — результати відтворювані.
    std::filesystem::remove(databaseFile);

    auto storage = createStorage(databaseFile);
    configureStorage(storage);

    const std::vector<User> users = {
        {0, "o.kovalenko",  "Olena Kovalenko",  "Accounting", 500,  "2026-09-01"},
        {0, "i.petrenko",   "Ivan Petrenko",    "IT",         1000, "2026-09-01"},
        {0, "m.shevchenko", "Maria Shevchenko", "Marketing",  800,  "2026-09-15"},
        {0, "a.bondar",     "Andrii Bondar",    "HR",         300,  "2026-10-01"},
        {0, "d.melnyk",     "Dmytro Melnyk",    "IT",         1000, "2026-10-20"},
    };

    std::vector<int> ids;
    storage.transaction([&]() -> bool
    {
        for (const auto& user : users)
        {
            ids.push_back(storage.insert(user));
        }

        const std::vector<PrintJob> jobs = {
            {0, ids[0], "invoice_nov.pdf",        "HP-LaserJet-1", 12,  2,  3, "printed",   "2026-11-24 09:10"},
            {0, ids[0], "annual_report.docx",     "HP-LaserJet-1", 48,  1,  2, "printed",   "2026-11-24 11:30"},
            {0, ids[0], "tax_forms.pdf",          "HP-LaserJet-1", 6,   3,  4, "queued",    "2026-11-25 08:45"},

            {0, ids[1], "server_logs.txt",        "Canon-iR-2",    120, 1,  1, "failed",    "2026-11-24 10:00"},
            {0, ids[1], "network_diagram.pdf",    "Canon-iR-2",    3,   1,  3, "printed",   "2026-11-24 10:20"},
            {0, ids[1], "manual_v2.pdf",          "Canon-iR-2",    86,  1,  2, "printing",  "2026-11-25 09:00"},
            {0, ids[1], "badge_list.xlsx",        "HP-LaserJet-1", 2,   5,  5, "queued",    "2026-11-25 09:05"},

            {0, ids[2], "brochure.pdf",           "Epson-Color-3", 16,  20, 4, "printed",   "2026-11-24 13:00"},
            {0, ids[2], "poster_a3.png",          "Epson-Color-3", 1,   10, 5, "printing",  "2026-11-25 10:15"},
            {0, ids[2], "campaign_plan.docx",     "Canon-iR-2",    22,  2,  3, "queued",    "2026-11-25 10:40"},

            {0, ids[3], "contract_template.docx", "HP-LaserJet-1", 8,   15, 2, "printed",   "2026-11-24 14:20"},
            {0, ids[3], "vacation_orders.pdf",    "HP-LaserJet-1", 4,   1,  1, "cancelled", "2026-11-24 15:00"},

            {0, ids[4], "api_spec.pdf",           "Canon-iR-2",    64,  1,  2, "printed",   "2026-11-24 16:10"},
            {0, ids[4], "test_report.pdf",        "Canon-iR-2",    18,  2,  3, "queued",    "2026-11-25 11:00"},
            {0, ids[4], "photo_id.jpg",           "Epson-Color-3", 1,   1,  5, "failed",    "2026-11-25 11:20"},
        };

        for (const auto& job : jobs)
        {
            storage.insert(job);
        }
        return true;
    });

    std::cout << "Тестову базу " << databaseFile << " підготовлено: "
              << storage.count<User>() << " користувачів, "
              << storage.count<PrintJob>() << " документів друку\n";
}
