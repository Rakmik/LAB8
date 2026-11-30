#include "ConsoleOutput.h"

#include <cstdlib>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <streambuf>

#ifdef _WIN32
// Оголошення з Windows API без підключення <windows.h> (уникаємо макросів min/max/DELETE).
extern "C" __declspec(dllimport) int __stdcall SetConsoleOutputCP(unsigned int codePageId);
#endif

namespace
{
    // Буфер, що дублює вивід у два потоки: консоль і файл журналу.
    class TeeBuffer : public std::streambuf
    {
    public:
        TeeBuffer(std::streambuf* first, std::streambuf* second)
            : first_(first), second_(second) {}

    protected:
        int overflow(int ch) override
        {
            if (ch == traits_type::eof())
            {
                return traits_type::not_eof(ch);
            }
            const auto c = static_cast<char>(ch);
            const bool ok1 = first_->sputc(c) != traits_type::eof();
            const bool ok2 = second_->sputc(c) != traits_type::eof();
            return (ok1 && ok2) ? ch : traits_type::eof();
        }

        int sync() override
        {
            const int r1 = first_->pubsync();
            const int r2 = second_->pubsync();
            return (r1 == 0 && r2 == 0) ? 0 : -1;
        }

    private:
        std::streambuf* first_;
        std::streambuf* second_;
    };

    std::ofstream logFile;
    std::streambuf* originalCout = nullptr;
    std::streambuf* originalCerr = nullptr;

    void restoreStreams()
    {
        std::cout.flush();
        std::cerr.flush();
        std::cout.rdbuf(originalCout);
        std::cerr.rdbuf(originalCerr);
    }
}

void setupConsole()
{
#ifdef _WIN32
    SetConsoleOutputCP(65001); // CP_UTF8
#endif

    // Копія всього виводу зберігається у run_output.txt (робочий каталог програми).
    logFile.open("run_output.txt", std::ios::out | std::ios::trunc);
    if (logFile)
    {
        static TeeBuffer coutTee(std::cout.rdbuf(), logFile.rdbuf());
        static TeeBuffer cerrTee(std::cerr.rdbuf(), logFile.rdbuf());
        originalCout = std::cout.rdbuf(&coutTee);
        originalCerr = std::cerr.rdbuf(&cerrTee);
        std::atexit(restoreStreams);
    }

    std::cout << std::fixed << std::setprecision(1);
}

void printHeader(const std::string& title)
{
    std::cout << "\n==================================================================\n"
              << " " << title << '\n'
              << "==================================================================\n";
}

void printSubHeader(const std::string& title)
{
    std::cout << "\n--- " << title << " ---\n";
}

void printUserTableHeader()
{
    std::cout << std::left
              << std::setw(4) << "ID" << "| "
              << std::setw(14) << "Login" << "| "
              << std::setw(18) << "Full name" << "| "
              << std::setw(11) << "Department" << "| "
              << std::setw(6) << "Quota" << "| "
              << "Registered" << '\n';
}

void printUser(const User& user)
{
    std::cout << std::left
              << std::setw(4) << user.id << "| "
              << std::setw(14) << user.login << "| "
              << std::setw(18) << user.fullName << "| "
              << std::setw(11) << user.department << "| "
              << std::setw(6) << user.pageQuota << "| "
              << user.registeredAt << '\n';
}

void printJobTableHeader()
{
    std::cout << std::left
              << std::setw(4) << "ID" << "| "
              << std::setw(5) << "User" << "| "
              << std::setw(21) << "File" << "| "
              << std::setw(14) << "Printer" << "| "
              << std::setw(6) << "Pages" << "| "
              << std::setw(7) << "Copies" << "| "
              << std::setw(3) << "Pr" << "| "
              << std::setw(10) << "Status" << "| "
              << "Submitted" << '\n';
}

void printJob(const PrintJob& job)
{
    std::cout << std::left
              << std::setw(4) << job.id << "| "
              << std::setw(5) << job.userId << "| "
              << std::setw(21) << job.fileName << "| "
              << std::setw(14) << job.printerName << "| "
              << std::setw(6) << job.pages << "| "
              << std::setw(7) << job.copies << "| "
              << std::setw(3) << job.priority << "| "
              << std::setw(10) << job.status << "| "
              << job.submittedAt << '\n';
}
