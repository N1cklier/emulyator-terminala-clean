// Подключаем необходимые библиотеки
#include <windows.h>    // Для работы с Windows API (функции WinAPI)
#include <iostream>     // Для ввода-вывода в консоль (cout, cin)
#include <string>       // Для работы со строками string
#include <vector>       // Для работы с динамическими массивами vector
#include <fstream>      // Для работы с файлами (чтение скриптов)

// Конфигурация - глобальные переменные для хранения параметров
std::string vfsPath = ".";      // Путь к VFS по умолчанию (текущая папка)
std::string scriptPath = "";    // Путь к скрипту по умолчанию (пусто)

// Функция установки правильной кодировки консоли для русских букв
void SetConsoleEncoding() {
    SetConsoleOutputCP(1251); // Устанавливаем кодировку вывода консоли Windows-1251 (кириллица)
    SetConsoleCP(1251);       // Устанавливаем кодировку ввода консоли Windows-1251
}

// Функция для получения имени текущего пользователя Windows
std::string GetUsername() {
    char username[256];        // Создаем буфер для хранения имени пользователя (256 символов)
    DWORD size = sizeof(username); // Получаем размер буфера
    GetUserNameA(username, &size); // Вызываем Windows API функцию для получения имени пользователя
    return std::string(username);  // Преобразуем char[] в string и возвращаем
}

// Функция для получения имени компьютера (hostname)
std::string GetHostname() {
    char hostname[256];        // Создаем буфер для хранения имени компьютера
    DWORD size = sizeof(hostname); // Получаем размер буфера
    GetComputerNameA(hostname, &size); // Вызываем Windows API функцию для получения имени компьютера
    return std::string(hostname);  // Преобразуем в string и возвращаем
}

// Парсер командной строки с поддержкой кавычек
std::vector<std::string> ParseCommand(const std::string& input) {
    std::vector<std::string> args; // Вектор для хранения аргументов команды
    std::string current;           // Текущий накапливаемый аргумент
    bool inQuotes = false;         // Флаг: находимся ли внутри кавычек

    // Проходим по каждому символу входной строки
    for (char c : input) {
        if (c == '"') {            // Если встретили кавычку
            inQuotes = !inQuotes;  // Меняем состояние флага (вход/выход из кавычек)
        }
        else if (c == ' ' && !inQuotes) { // Если пробел и НЕ внутри кавычек
            if (!current.empty()) {    // Если текущий аргумент не пустой
                args.push_back(current); // Добавляем аргумент в вектор
                current.clear();       // Очищаем текущий аргумент
            }
        }
        else {                  // Любой другой символ
            current += c;       // Добавляем символ к текущему аргументу
        }
    }

    // После обработки всех символов проверяем остался ли незавершенный аргумент
    if (!current.empty()) {
        args.push_back(current); // Добавляем последний аргумент в вектор
    }

    return args; // Возвращаем вектор аргументов
}

// Выполнение скрипта
void RunScript() {
    if (scriptPath.empty()) return;  // Если скрипт не указан - выходим

    std::ifstream file(scriptPath);  // Открываем файл скрипта для чтения
    if (!file.is_open()) {           // Проверяем, открылся ли файл
        std::cout << "Ошибка: невозможно открыть скрипт " << scriptPath << std::endl;
        return; // Если не открылся - выходим с ошибкой
    }

    std::string line; // Переменная для хранения строки скрипта
    while (std::getline(file, line)) { // Читаем файл построчно
        if (line.empty() || line[0] == '#') continue; // Пропускаем пустые строки и комментарии

        std::cout << "$ " << line << std::endl; // Показываем команду как будто её ввел пользователь

        auto args = ParseCommand(line);  // Парсим команду из скрипта
        if (args.empty()) continue;      // Если строка пустая - пропускаем

        std::string cmd = args[0];       // Первое слово - команда

        if (cmd == "exit") {             // Обработка exit в скрипте
            std::cout << "Выход из скрипта" << std::endl;
            break;  // Выходим из цикла (прекращаем выполнение скрипта)
        }
        else if (cmd == "conf-dump") {   // Обработка conf-dump в скрипте
            std::cout << "VFS Path: " << vfsPath << std::endl;
            std::cout << "Script Path: " << scriptPath << std::endl;
        }
        else if (cmd == "ls" || cmd == "cd") { // Обработка ls и cd в скрипте
            std::cout << "Команда: " << cmd;
            for (size_t i = 1; i < args.size(); i++) { // Выводим аргументы
                std::cout << " " << args[i];
            }
            std::cout << std::endl;
        }
        else { // Неизвестная команда в скрипте
            std::cout << "Ошибка: неизвестная команда в скрипте: " << cmd << std::endl;
            std::cout << "Скрипт остановлен" << std::endl;
            break; // Останавливаем выполнение скрипта при ошибке
        }
    }
}

// Обработчик команд - выполняет соответствующие действия для каждой команды
void HandleCommand(const std::vector<std::string>& args) {
    if (args.empty()) return; // Если нет аргументов - выходим

    std::string command = args[0]; // Первый аргумент - это имя команды

    // Обработка команды exit
    if (command == "exit") {
        std::cout << "Завершение работы эмулятора..." << std::endl; // Сообщение о выходе
        exit(0); // Завершение программы с кодом 0 (успех)
    }
    // Обработка команды conf-dump
    else if (command == "conf-dump") {
        std::cout << "VFS Path: " << vfsPath << std::endl;
        std::cout << "Script Path: " << scriptPath << std::endl;
    }
    // Обработка команды ls (заглушка)
    else if (command == "ls") {
        std::cout << "Команда: ls" << std::endl;    // Выводим имя команды
        std::cout << "Аргументы: ";                 // Выводим сообщение для аргументов
        for (size_t i = 1; i < args.size(); i++) {  // Проходим по всем аргументам (кроме первого)
            std::cout << args[i] << " ";            // Выводим каждый аргумент
        }
        std::cout << std::endl; // Переход на новую строку
    }
    // Обработка команды cd (заглушка)
    else if (command == "cd") {
        std::cout << "Команда: cd" << std::endl;    // Выводим имя команды
        std::cout << "Аргументы: ";                 // Выводим сообщение для аргументов
        for (size_t i = 1; i < args.size(); i++) {  // Проходим по всем аргументам
            std::cout << args[i] << " ";            // Выводим каждый аргумент
        }
        std::cout << std::endl; // Переход на новую строку
    }
    // Обработка неизвестной команды
    else {
        std::cout << "Ошибка: неизвестная команда '" << command << "'" << std::endl; // Сообщение об ошибке
    }
}

// Главная функция программы с параметрами для приема аргументов командной строки
int main(int argc, char* argv[]) {
    // Устанавливаем правильную кодировку для поддержки русских букв
    SetConsoleEncoding();

    // Простой парсинг аргументов командной строки
    for (int i = 1; i < argc; i++) { // Проходим по всем аргументам
        std::string arg = argv[i]; // Текущий аргумент
        if (arg == "--vfs-path" && i + 1 < argc) { // Если это --vfs-path и есть следующий аргумент
            vfsPath = argv[++i]; // Сохраняем следующий аргумент как путь VFS
        }
        else if (arg == "--script" && i + 1 < argc) { // Если это --script и есть следующий аргумент
            scriptPath = argv[++i]; // Сохраняем следующий аргумент как путь к скрипту
        }
    }

    // Вывод параметров при запуске
    std::cout << "Запуск с параметрами:" << std::endl;
    std::cout << "VFS Path: " << vfsPath << std::endl;
    std::cout << "Script Path: " << scriptPath << std::endl;
    std::cout << "====================================" << std::endl;

    // Устанавливаем заголовок окна консоли в формате "Эмулятор - [user@hostname]"
    std::string title = "Эмулятор - [" + GetUsername() + "@" + GetHostname() + "]";
    SetConsoleTitleA(title.c_str()); // Windows API функция для установки заголовка

    // Выполнение скрипта если указан
    if (!scriptPath.empty()) { // Если путь к скрипту не пустой
        RunScript(); // Запускаем выполнение скрипта
        std::cout << "====================================" << std::endl;
    }

    // Основной цикл REPL
    while (true) {
        std::cout << "\n$ "; // Выводим приглашение командной строки

        std::string input; // Переменная для хранения ввода пользователя
        std::getline(std::cin, input); // Читаем всю строку ввода

        if (input.empty()) continue; // Если пустая строка - пропускаем итерацию

        auto args = ParseCommand(input); // Парсим введенную команду на аргументы
        HandleCommand(args); // Обрабатываем команду
    }

    return 0; // Возвращаем код успешного завершения (никогда не выполнится из-за бесконечного цикла)
}