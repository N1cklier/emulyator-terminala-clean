// Подключаем необходимые библиотеки
#include <windows.h>    // Для работы с Windows API (функции WinAPI)
#include <iostream>     // Для ввода-вывода в консоль (cout, cin)
#include <string>       // Для работы со строками string
#include <vector>       // Для работы с динамическими массивами vector
#include <fstream>      // Для работы с файлами (чтение скриптов)
#include <map>          // Для работы с ассоциативными массивами (храним структуру VFS)
#include <memory>       // Для умных указателей
#include <sstream>      // для std::stringstream
#include <stdio.h>      // для _popen, _pclose

// Конфигурация - глобальные переменные для хранения параметров
std::string vfsPath = ".";      // Путь к VFS по умолчанию (текущая папка)
std::string scriptPath = "";    // Путь к скрипту по умолчанию (пусто)

// Функция установки правильной кодировки консоли для русских букв
void SetConsoleEncoding() {
    SetConsoleOutputCP(1251); // Устанавливаем кодировку вывода консоли Windows-1251 (кириллица)
    SetConsoleCP(1251);       // Устанавливаем кодировку ввода консоли Windows-1251
}

// Структура для хранения информации о файле в VFS
struct VFSFile {
    std::string name;           // Имя файла
    std::string content;        // Содержимое файла
    bool isDirectory;           // Флаг: это директория?
    std::map<std::string, std::shared_ptr<VFSFile>> children; // Дочерние файлы/папки
    // Конструктор для создания файла
    VFSFile(const std::string& fileName, bool isDir = false)
        : name(fileName), isDirectory(isDir) {}
};

// Глобальный корень VFS
std::shared_ptr<VFSFile> vfsRoot = nullptr;
std::shared_ptr<VFSFile> currentDirectory = nullptr;

// Функция для создания пути в VFS (разделение пути на компоненты)
std::vector<std::string> SplitPath(const std::string& path) {
    std::vector<std::string> parts;  // Вектор для хранения частей пути
    std::string current;             // Текущая накапливаемая часть пути
    // Проходим по каждому символу пути
    for (char c : path) {
        if (c == '/' || c == '\\') { // Если разделитель пути
            if (!current.empty()) {  // Если текущая часть не пустая
                parts.push_back(current); // Добавляем в вектор
                current.clear();     // Очищаем для следующей части
            }
        }
        else {
            current += c;           // Добавляем символ к текущей части
        }
    }
    // Добавляем последнюю часть если она не пустая
    if (!current.empty()) {
        parts.push_back(current);
    }
    return parts; // Возвращаем разделенный путь
}

// Функция для навигации по VFS (получение файла/папки по пути)
std::shared_ptr<VFSFile> GetVFSNode(const std::string& path) {
    if (!vfsRoot) return nullptr; // Если VFS не инициализирована - возвращаем nullptr
    // определяем начальную точку: если путь абсолютный - с корня, иначе - с текущей директории
    std::shared_ptr<VFSFile> startPoint = vfsRoot;
    if (!path.empty() && path[0] != '/') {
        startPoint = currentDirectory;  // относительный путь - начинаем с текущей директории
    }
    auto parts = SplitPath(path); // Разбиваем путь на части
    std::shared_ptr<VFSFile> current = startPoint; // Начинаем с корня
    // Проходим по всем частям пути
    for (const auto& part : parts) {
        if (part == "." || part.empty()) { // Если текущая директория или пустая часть
            continue; // Текущая директория - остаемся на месте
        }
        else if (part == "..") { // Если родительская директория
            current = vfsRoot; // Возвращаем корень
        }
        else { // Обычное имя файла/папки
            if (current->children.find(part) != current->children.end()) {
                current = current->children[part]; // Переходим к дочернему элементу
            }
            else {
                return nullptr; // Если элемент не найден - возвращаем nullptr
            }
        }
    }
    return current; // Возвращаем найденный узел
}

// Функция для создания VFS по умолчанию в памяти
void CreateDefaultVFS() {
    // Создаем корневую папку (главную директорию)
    vfsRoot = std::make_shared<VFSFile>("", true);
    // Создаем основные папки как в настоящем Linux
    auto system_files = std::make_shared<VFSFile>("system", true);      // Системные файлы
    auto user_home = std::make_shared<VFSFile>("home", true);           // Домашние папки пользователей
    auto programs = std::make_shared<VFSFile>("programs", true);        // Программы
    auto temp_files = std::make_shared<VFSFile>("temp", true);          // Временные файлы
    // Добавляем папки в корневую директорию
    vfsRoot->children["system"] = system_files;
    vfsRoot->children["home"] = user_home;
    vfsRoot->children["programs"] = programs;
    vfsRoot->children["temp"] = temp_files;
    // Создаем папку для студента в домашней директории
    auto student_folder = std::make_shared<VFSFile>("student", true);
    user_home->children["student"] = student_folder;
    // Файл с инструкцией
    auto readme = std::make_shared<VFSFile>("README.txt", false);
    readme->content = "ДОБРО ПОЖАЛОВАТЬ В ЭМУЛЯТОР ТЕРМИНАЛА!\n\n"
        "Доступные команды:\n"
        "ls    - показать файлы в текущей папке\n"
        "cd    - перейти в другую папку\n"
        "exit  - выйти из программы\n\n"
        "Примеры:\n"
        "ls home/student\n";
    student_folder->children["README.txt"] = readme;
    // Файл с примером настроек
    auto config = std::make_shared<VFSFile>("config.txt", false);
    config->content = "Настройки пользователя:\n"
        "Имя: Студент\n"
        "Группа: 2 курс\n"
        "Язык: Русский\n"
        "Тема: Темная";
    student_folder->children["config.txt"] = config;
    // Файл с лабораторной работой
    auto lab1 = std::make_shared<VFSFile>("lab1.txt", false);
    lab1->content = "Отчет по лабораторной работе 1";
    student_folder->children["lab1.txt"] = lab1;
    // Создаем вложенные папки для демонстрации структуры
    auto documents = std::make_shared<VFSFile>("documents", true);
    student_folder->children["documents"] = documents;
    auto projects = std::make_shared<VFSFile>("projects", true);
    documents->children["projects"] = projects;
    auto university = std::make_shared<VFSFile>("university", true);
    projects->children["university"] = university;
    // Глубокий файл
    auto name = std::make_shared<VFSFile>("name.txt", false);
    name->content = "РТУ МИРЭА";
    university->children["name.txt"] = name;
    // Создаем файл в system папке
    auto system_info = std::make_shared<VFSFile>("system_info.txt", false);
    system_info->content = "Информация о системе:\n"
        "ОС: Эмулятор терминала\n"
        "Версия: 1.0\n"
        "Пользователь: student";
    system_files->children["system_info.txt"] = system_info;
    // Создаем пример программы в programs папке
    auto hello_program = std::make_shared<VFSFile>("hello.py", false);
    hello_program->content = "print('Привет от эмулятора терминала!')";
    programs->children["hello.py"] = hello_program;
    std::cout << "Создана VFS по умолчанию" << std::endl;
}

// Функция для загрузки VFS из ZIP-архива
bool LoadVFSFromZip(const std::string& zipPath) {
    std::cout << "Загрузка VFS из архива: " << zipPath << std::endl;
    // Проверяем существование файла
    DWORD attrs = GetFileAttributesA(zipPath.c_str());
    if (attrs == INVALID_FILE_ATTRIBUTES) {
        std::cout << "Ошибка: архив не найден" << std::endl;
        return false;
    }
    // Команда PowerShell для получения списка файлов в архиве
    std::string listCommand = "powershell -Command \"& {Add-Type -A 'System.IO.Compression.FileSystem'; $zip = [IO.Compression.ZipFile]::OpenRead('" + zipPath + "'); $zip.Entries.FullName; $zip.Dispose()}\"";
    std::cout << "Чтение структуры архива..." << std::endl;
    // Выполняем команду и получаем результат
    FILE* pipe = _popen(listCommand.c_str(), "r");
    if (!pipe) {
        std::cout << "Ошибка: не удалось выполнить PowerShell" << std::endl;
        return false;
    }
    char buffer[128];
    std::string result = "";
    while (fgets(buffer, sizeof(buffer), pipe) != NULL) {
        result += buffer;
    }
    _pclose(pipe);
    // Создаем VFS на основе реальной структуры архива
    vfsRoot = std::make_shared<VFSFile>("", true);
    // Парсим результат (каждая строка - путь к файлу в архиве)
    std::stringstream ss(result);
    std::string line;
    int fileCount = 0;
    while (std::getline(ss, line)) {
        if (!line.empty()) {
            // Убираем лишние пробелы и переводы строк
            line.erase(0, line.find_first_not_of(" \t\r\n"));
            line.erase(line.find_last_not_of(" \t\r\n") + 1);
            if (!line.empty()) {
                std::cout << "Найден файл в архиве: " << line << std::endl;
                fileCount++;
                // Создаем структуру в VFS
                auto parts = SplitPath(line);
                std::shared_ptr<VFSFile> current = vfsRoot;
                for (size_t i = 0; i < parts.size(); i++) {
                    bool isLast = (i == parts.size() - 1);
                    if (current->children.find(parts[i]) == current->children.end()) {
                        current->children[parts[i]] = std::make_shared<VFSFile>(parts[i], !isLast);
                    }
                    current = current->children[parts[i]];
                    // Если это файл (не папка), читаем его содержимое
                    if (isLast) {
                        // Команда для чтения содержимого файла из архива
                        std::string readCommand = "powershell -Command \"& {Add-Type -A 'System.IO.Compression.FileSystem'; $zip = [IO.Compression.ZipFile]::OpenRead('" + zipPath + "'); $entry = $zip.GetEntry('" + line + "'); $stream = $entry.Open(); $reader = New-Object System.IO.StreamReader($stream); $content = $reader.ReadToEnd(); $reader.Close(); $stream.Close(); $zip.Dispose(); Write-Output $content}\"";
                        FILE* contentPipe = _popen(readCommand.c_str(), "r");
                        if (contentPipe) {
                            std::string content = "";
                            char contentBuffer[128];
                            while (fgets(contentBuffer, sizeof(contentBuffer), contentPipe) != NULL) {
                                content += contentBuffer;
                            }
                            _pclose(contentPipe);
                            current->content = content;
                        }
                    }
                }
            }
        }
    }
    if (fileCount == 0) {
        std::cout << "Предупреждение: архив пуст или нечитаем" << std::endl;
        // Создаем демо-файл
        auto demo = std::make_shared<VFSFile>("archive_info.txt", false);
        demo->content = "Архив: " + zipPath + "\nФайлов обнаружено: 0";
        vfsRoot->children["archive_info.txt"] = demo;
    }
    std::cout << "Загружено файлов из архива: " << fileCount << std::endl;
    return true;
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
        std::cout << "VFS Root: " << (vfsRoot ? "инициализирована" : "Не инициализирована") << std::endl;
    }
    // Обработка команды ls
    else if (command == "ls") {
        if (!vfsRoot) {
            std::cout << "Ошибка: VFS не инициализирована" << std::endl;
            return;
        }
        std::shared_ptr<VFSFile> targetDir = currentDirectory;  // Используем текущую директорию
        if (args.size() > 1) {
            std::string path = args[1];
            targetDir = GetVFSNode(path);
            if (!targetDir) {
                std::cout << "Ошибка: путь не найден - " << path << std::endl;
                return;
            }
        }
        if (!targetDir->isDirectory) {
            std::cout << "Ошибка: не является директорией" << std::endl;
            return;
        }
        std::cout << "Содержимое " << (args.size() > 1 ? args[1] : "текущей директории") << ":" << std::endl;
        for (const auto& entry : targetDir->children) {
            std::cout << entry.first << std::endl;
        }
    }
    // Обработка команды cd
    else if (command == "cd") {
        if (args.size() < 2) {
            std::cout << "Ошибка: укажите путь для cd" << std::endl;
            return;
        }
        std::string path = args[1];
        auto node = GetVFSNode(path);
        if (!node) {
            std::cout << "Ошибка: путь не найден - " << path << std::endl;
            return;
        }
        if (!node->isDirectory) {
            std::cout << "Ошибка: " << path << " не является директорией" << std::endl;
            return;
        }
        currentDirectory = node;  // сохраняем новую текущую директорию
        std::cout << "Переход в директорию: " << path << std::endl;
    }
    // Обработка неизвестной команды
    else {
        std::cout << "Ошибка: неизвестная команда '" << command << "'" << std::endl; // Сообщение об ошибке
    }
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
            HandleCommand(args);
        }
        else { // Неизвестная команда в скрипте
            std::cout << "Ошибка: неизвестная команда в скрипте: " << cmd << std::endl;
            std::cout << "Скрипт остановлен" << std::endl;
            break; // Останавливаем выполнение скрипта при ошибке
        }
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
    // Инициализация VFS
    if (!vfsPath.empty() && vfsPath != ".") {
        // Пытаемся загрузить VFS из ZIP-архива
        if (!LoadVFSFromZip(vfsPath)) {
            std::cout << "Не удалось загрузить VFS из архива, создаем VFS по умолчанию" << std::endl;
            CreateDefaultVFS();
        }
    }
    else {
        // Создаем VFS по умолчанию в памяти
        CreateDefaultVFS();
    }
    currentDirectory = vfsRoot;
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