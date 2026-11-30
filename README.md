# LAB8

# PrintQueueORM — Лабораторна робота №8, варіант 6

**Предметна область:** система керування чергою друку.
**Сутності:** `User` (користувач, 1) → `PrintJob` (документ друку, N).

Застосунок демонструє роботу з SQLite через «сирий» SQLite C API та через ORM-бібліотеку
`sqlite_orm`: ORM-відображення, зв'язок 1:N із зовнішнім ключем, патерн Repository (CRUD),
запити (фільтрація, сортування, LIMIT, агрегати, GROUP BY/HAVING, INNER JOIN) і транзакції
(COMMIT, ROLLBACK, порівняння з виконанням без транзакції).

## Вимоги
- Visual Studio 2022 (17.6+) з компонентами «Desktop development with C++», «C++ CMake tools for Windows» та «vcpkg package manager»
- C++20, CMake ≥ 3.21, vcpkg (manifest mode)

## Структура
```
CMakeLists.txt            – збирання проєкту
CMakePresets.json         – пресети x64-debug / x64-release (toolchain vcpkg через $env{VCPKG_ROOT})
vcpkg.json                – залежності sqlite3, sqlite-orm (+ builtin-baseline)
include/
  User.h, PrintJob.h                      – моделі даних
  Database.h                              – ORM-відображення (make_storage), configureStorage()
  IUserRepository.h                       – інтерфейс репозиторію
  SQLiteUserRepository.h                  – реалізація репозиторію на sqlite_orm
  PrintQueueService.h                     – транзакційна операція (списання квоти + постановка в чергу)
  CApiDemo.h, Demos.h, TestData.h         – демонстраційні сценарії
  ConsoleOutput.h                         – форматований вивід у консоль
src/                       – відповідні .cpp та main.cpp
```

## Збирання та запуск у Visual Studio
1. `File → Open → Folder…` і вибрати каталог проєкту.
2. VS автоматично зчитає `CMakePresets.json`, vcpkg встановить `sqlite3` і `sqlite-orm`
   (перша конфігурація триває кілька хвилин).
3. У списку конфігурацій вибрати **x64-debug**, ціль запуску — **PrintQueueORM.exe**.
4. `Build → Build All` (Ctrl+Shift+B), потім `Debug → Start Without Debugging` (Ctrl+F5).

## Збирання з командного рядка (Developer PowerShell for VS)
```powershell
cmake --preset x64-debug
cmake --build --preset x64-debug
cd out/build/x64-debug
./PrintQueueORM.exe
```
Якщо змінна `VCPKG_ROOT` не задана (окремо встановлений vcpkg), передайте шлях явно:
`cmake --preset x64-debug -DCMAKE_TOOLCHAIN_FILE=<vcpkg-root>/scripts/buildsystems/vcpkg.cmake`.

## Бази даних, які створює програма
| Файл | Призначення |
|------|-------------|
| `printqueue_capi.db` | демонстрація SQLite C API |
| `printqueue_crud.db` | базові операції ORM, зв'язок 1:N, Repository |
| `printqueue.db` | контрольований набір даних, запити, COMMIT / ROLLBACK |
| `printqueue_no_tx.db` | ті самі операції без явної транзакції |

Усі файли створюються заново при кожному запуску, тому результати відтворювані.
