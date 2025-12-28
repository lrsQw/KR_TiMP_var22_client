/** @file
 * @author Киреев Д.В.
 * @version 1.0
 * @date 22.12.2025
 * @copyright ИБСТ ПГУ
 * @brief Файл реализации модуля клиента сетевого приложения векторных вычислений
 */

#include "client.h"

/**
 * @brief Реализация класса CommandLineParser
 */

/**
 * @brief Отобразить справку по использованию программы
 * 
 * Выводит в стандартный вывод подробное описание доступных опций командной строки
 * и примеры использования приложения.
 */
void CommandLineParser::showHelp() {
    cout << "Использование: client [опции]\n\n"
         << "Опции:\n"
         << "  -a, --address ADDR    Адрес сервера (обязательно)\n"
         << "  -p, --port PORT       Порт сервера (по умолчанию: " << DEFAULT_PORT << ")\n"
         << "  -i, --input FILE      Входной файл с векторами в формате TXT (обязательно)\n"
         << "  -o, --output FILE     Выходной файл для результатов в формате BIN (обязательно)\n"
         << "  -c, --config FILE     Файл аутентификации (по умолчанию: " << DEFAULT_AUTH_FILE << ")\n"
         << "  -h, --help            Показать справку\n\n"
         << "Пример:\n"
         << "client -a 127.0.0.1 -p 33333 -i vectors.txt -o result.bin\n";
}

/**
 * @brief Разобрать аргументы командной строки
 * @param argc Количество аргументов
 * @param argv Массив аргументов
 * @return Структура ClientParams с извлеченными параметрами
 * @throw runtime_error При некорректных аргументах или отсутствии обязательных параметров
 * 
 * Использует getopt_long для разбора как коротких (-a), так и длинных (--address) опций.
 * Проверяет корректность порта (1-65535) и наличие обязательных параметров.
 */
ClientParams CommandLineParser::parse(int argc, char* argv[]) {
    ClientParams params;
    
    // Если только имя программы, показываем справку
    if (argc == 1) {
        params.showHelp = true;
        return params;
    }
    
    static struct option longOptions[] = {
        {"address", required_argument, nullptr, 'a'},
        {"port", required_argument, nullptr, 'p'},
        {"input", required_argument, nullptr, 'i'},
        {"output", required_argument, nullptr, 'o'},
        {"config", required_argument, nullptr, 'c'},
        {"help", no_argument, nullptr, 'h'},
        {nullptr, 0, nullptr, 0}
    };
    
    // Сброс getopt
    optind = 1;
    
    int opt;
    while ((opt = getopt_long(argc, argv, "a:p:i:o:c:h", longOptions, nullptr)) != -1) {
        switch (opt) {
            case 'a':
                params.serverAddress = optarg;
                break;
            case 'p':
                params.serverPort = atoi(optarg);
                if (params.serverPort <= 0 || params.serverPort > 65535) {
                    throw runtime_error("Некорректный номер порта");
                }
                break;
            case 'i':
                params.inputFile = optarg;
                break;
            case 'o':
                params.outputFile = optarg;
                break;
            case 'c':
                params.authFile = optarg;
                break;
            case 'h':
                params.showHelp = true;
                break;
            default:
                throw runtime_error("Неизвестная опция командной строки");
        }
    }
    
    // Проверка обязательных параметров
    if (!params.showHelp) {
        if (params.serverAddress.empty()) {
            throw runtime_error("Не указан адрес сервера (опция -a)");
        }
        if (params.inputFile.empty()) {
            throw runtime_error("Не указан входной файл (опция -i)");
        }
        if (params.outputFile.empty()) {
            throw runtime_error("Не указан выходной файл (опция -o)");
        }
    }
    
    return params;
}

/**
 * @brief Реализация класса ConfigReader
 */

/**
 * @brief Проверить формат строки аутентификации
 * @param line Строка для проверки
 * @return true если строка содержит двоеточие, false в противном случае
 * 
 * Проверяет, что строка содержит символ двоеточия, разделяющий логин и пароль.
 */
bool ConfigReader::validateAuthFormat(const string& line) {
    return line.find(':') != string::npos;
}

/**
 * @brief Прочитать данные аутентификации из файла
 * @param filename Имя файла с данными аутентификации
 * @return Структура AuthData с логином и паролем
 * @throw runtime_error При ошибках открытия файла или неверном формате
 * 
 * Ожидает формат файла: "логин:пароль" в первой строке.
 * Проверяет, что оба поля не пустые.
 */
AuthData ConfigReader::readAuthData(const string& filename) {
    ifstream file(filename);
    if (!file.is_open()) {
        throw runtime_error("Не удалось открыть файл аутентификации: " + filename);
    }
    string line;
    if (!getline(file, line)) {
        throw runtime_error("Файл аутентификации пуст: " + filename);
    }
    if (!validateAuthFormat(line)) {
        throw runtime_error("Некорректный формат файла аутентификации");
    }
    AuthData auth;
    size_t colonPos = line.find(':');
    auth.setLogin(line.substr(0, colonPos));
    auth.setPassword(line.substr(colonPos + 1));
    
    if (auth.getLogin().empty() || auth.getPassword().empty()) {
        throw runtime_error("Логин или пароль не могут быть пустыми");
    }
    return auth;
}

/**
 * @brief Реализация класса CryptoUtils
 */

/**
 * @brief Преобразовать строку в верхний регистр
 * @param str Исходная строка
 * @return Строка в верхнем регистре
 * 
 * Использует std::transform и ::toupper для преобразования каждого символа.
 */
string CryptoUtils::toUpperCase(const string& str) {
    string result = str;
    transform(result.begin(), result.end(), result.begin(), ::toupper);
    return result;
}

/**
 * @brief Обеспечить определенную длину шестнадцатеричной строки
 * @param hex Исходная шестнадцатеричная строка
 * @param length Требуемая длина
 * @return Шестнадцатеричная строка заданной длины (с добавлением нулей слева или обрезкой)
 * 
 * Если строка короче требуемой длины, добавляет нули слева.
 * Если строка длиннее, обрезает до требуемой длины.
 */
string CryptoUtils::ensureHexLength(const string& hex, size_t length) {
    string result = hex;
    while (result.length() < length) {
        result = "0" + result;
    }
    if (result.length() > length) {
        result = result.substr(0, length);
    }
    return result;
}

/**
 * @brief Сгенерировать случайную соль
 * @return Соль в шестнадцатеричном формате (16 символов в верхнем регистре)
 * 
 * Использует криптографически безопасный генератор случайных чисел (AutoSeededRandomPool)
 * для генерации 64-битной соли, затем кодирует ее в шестнадцатеричный формат.
 */
string CryptoUtils::generateSalt() {
    CPP::byte salt[SALT_BITS/8];
    CPP::AutoSeededRandomPool prng;
    prng.GenerateBlock(salt, sizeof(salt));
    
    string saltHex;
    CPP::ArraySource(salt, sizeof(salt), true,
        new CPP::HexEncoder(
            new CPP::StringSink(saltHex)));
    // Проверка длины строки
    saltHex = ensureHexLength(saltHex, SALT_HEX_LEN);
    saltHex = toUpperCase(saltHex);
    return saltHex;
}

/**
 * @brief Вычислить хэш SHA-224 от конкатенации соли и пароля
 * @param saltHex Соль в шестнадцатеричном формате
 * @param password Пароль пользователя
 * @return Хэш SHA-224 в шестнадцатеричном формате (верхний регистр)
 * 
 * Конкатенирует соль и пароль, вычисляет SHA-224 хэш от результата,
 * затем кодирует хэш в шестнадцатеричный формат.
 */
string CryptoUtils::computeSHA224(const string& saltHex, const string& password) {
    // Конкатенация соли и пароля
    string message = saltHex + password;
    CPP::SHA224 sha224;
    string hashHex;
    
    CPP::StringSource(message, true,
        new CPP::HashFilter(sha224,
            new CPP::HexEncoder(
                new CPP::StringSink(hashHex))));
    // Преобразуем в верхний регистр
    hashHex = toUpperCase(hashHex);
    return hashHex;
}

/**
 * @brief Реализация класса FileReader
 */

/**
 * @brief Разобрать строку с векторными данными
 * @param line Строка для разбора
 * @return Вектор 64-битных целых чисел
 * 
 * Разбивает строку по пробелам и преобразует каждую подстроку в int64_t.
 */
vector<int64_t> FileReader::parseVector(const string& line) {
    vector<int64_t> result;
    istringstream iss(line);
    int64_t value;
    while (iss >> value) {
        result.push_back(value);
    }
    return result;
}

/**
 * @brief Проверить формат файла
 * @param filename Имя файла для проверки
 * @return true если файл можно открыть, false в противном случае
 */
bool FileReader::validateFileFormat(const string& filename) {
    ifstream file(filename);
    return file.is_open();
}

/**
 * @brief Прочитать векторы из файла
 * @param filename Имя входного файла
 * @return Структура VectorData с прочитанными векторами
 * @throw runtime_error При ошибках открытия файла или неверном формате
 * 
 * Ожидает формат файла:
 * - Первая строка: количество векторов (uint32_t)
 * - Для каждого вектора: строка с размером вектора и его значениями через пробел
 */
VectorData FileReader::readVectors(const string& filename) {
    if (!validateFileFormat(filename)) {
        throw runtime_error("Не удалось открыть входной файл: " + filename);
    }
    ifstream file(filename);
    if (!file.is_open()) {
        throw runtime_error("Не удалось открыть входной файл: " + filename);
    }
    VectorData data;
    // Читаем количество векторов
    uint32_t vectorCount;
    if (!(file >> vectorCount)) {
        throw runtime_error("Ошибка чтения количества векторов");
    }
    // Пропускаем символ новой строки после числа
    file.ignore(numeric_limits<streamsize>::max(), '\n');
    // Читаем каждый вектор
    for (uint32_t i = 0; i < vectorCount; ++i) {
        string line;
        if (!getline(file, line)) {
            throw runtime_error("Ошибка чтения вектора " + to_string(i+1));
        }
        istringstream iss(line);
        uint32_t vectorSize;
        if (!(iss >> vectorSize)) {
            throw runtime_error("Ошибка чтения размера вектора " + to_string(i+1));
        }
        vector<int64_t> currentVector;
        for (uint32_t j = 0; j < vectorSize; ++j) {
            int64_t value;
            if (!(iss >> value)) {
                throw runtime_error("Ошибка чтения элемента вектора " + 
                                  to_string(i+1) + ", элемент " + to_string(j+1));
            }
            currentVector.push_back(value);
        }
        data.addVector(currentVector);
    }
    return data;
}

/**
 * @brief Реализация класса ResultWriter
 */

/**
 * @brief Записать 32-битное значение в формате little-endian
 * @param value Значение для записи
 * @param file Поток файла для записи
 * 
 * Преобразует значение в little-endian формат с помощью htole32 и записывает в файл.
 */
void ResultWriter::writeLittleEndian(uint32_t value, ofstream& file) {
    uint32_t leValue = htole32(value);
    file.write(reinterpret_cast<const char*>(&leValue), sizeof(leValue));
}

/**
 * @brief Записать 64-битное значение в формате little-endian
 * @param value Значение для записи
 * @param file Поток файла для записи
 * 
 * Преобразует значение в little-endian формат с помощью htole64 и записывает в файл.
 */
void ResultWriter::writeLittleEndian(int64_t value, ofstream& file) {
    uint64_t leValue = htole64(static_cast<uint64_t>(value));
    file.write(reinterpret_cast<const char*>(&leValue), sizeof(leValue));
}

/**
 * @brief Записать результаты в файл
 * @param filename Имя выходного файла
 * @param results Вектор результатов для записи
 * @throw runtime_error При ошибках создания файла
 * 
 * Записывает результаты в бинарный файл в формате:
 * - 32-битное количество результатов (little-endian)
 * - Каждый результат как 64-битное значение (little-endian)
 */
void ResultWriter::writeResults(const string& filename, const vector<int64_t>& results) {
    ofstream file(filename, ios::binary);
    if (!file.is_open()) {
        throw runtime_error("Не удалось создать выходной файл: " + filename);
    }
    // Запись количества результатов (little-endian)
    writeLittleEndian(static_cast<uint32_t>(results.size()), file);
    // Запись результатов (little-endian)
    for (int64_t result : results) {
        writeLittleEndian(result, file);
    }
}

/**
 * @brief Реализация класса NetworkClient
 */

/**
 * @brief Конструктор по умолчанию
 * 
 * Инициализирует дескриптор сокета значением -1 и устанавливает таймаут в 60 секунд.
 */
NetworkClient::NetworkClient() : sock(-1) {
    timeout.tv_sec = 60;
    timeout.tv_usec = 0;
}

/**
 * @brief Деструктор
 * 
 * Закрывает сокет если он был открыт (значение не -1).
 */
NetworkClient::~NetworkClient() {
    if (sock != -1) {
        close(sock);
    }
}

/**
 * @brief Обработать сетевую ошибку
 * @param error Описание ошибки
 * @throw runtime_error с комбинированным сообщением об ошибке
 * 
 * Комбинирует описание ошибки с текстом системной ошибки из errno.
 */
void NetworkClient::handleNetworkError(const string& error) {
    throw runtime_error(error + ": " + string(strerror(errno)));
}

/**
 * @brief Отправить 32-битное значение в формате little-endian
 * @param value Значение для отправки
 * @param sock Дескриптор сокета
 * @return true если отправка успешна, false в противном случае
 */
bool NetworkClient::sendLittleEndian(uint32_t value, int sock) {
    uint32_t leValue = htole32(value);
    ssize_t sent = send(sock, &leValue, sizeof(leValue), 0);
    return sent == sizeof(leValue);
}

/**
 * @brief Отправить 64-битное значение в формате little-endian
 * @param value Значение для отправки
 * @param sock Дескриптор сокета
 * @return true если отправка успешна, false в противном случае
 */
bool NetworkClient::sendLittleEndian(int64_t value, int sock) {
    uint64_t leValue = htole64(static_cast<uint64_t>(value));
    ssize_t sent = send(sock, &leValue, sizeof(leValue), 0);
    return sent == sizeof(leValue);
}

/**
 * @brief Получить 64-битное значение в формате little-endian
 * @param sock Дескриптор сокета
 * @return Полученное значение
 * @throw runtime_error При ошибках приема или неполных данных
 */
int64_t NetworkClient::receiveLittleEndianInt64(int sock) {
    uint64_t leResult;
    ssize_t bytesReceived = recv(sock, &leResult, sizeof(leResult), 0);    
    if (bytesReceived < 0) {
        handleNetworkError("Ошибка приема данных");
    }
    if (bytesReceived != sizeof(leResult)) {
        throw runtime_error("Неполный результат: получено " + 
                          to_string(bytesReceived) + " байт из " + 
                          to_string(sizeof(leResult)));
    }
    return static_cast<int64_t>(le64toh(leResult));
}

/**
 * @brief Подключиться к серверу
 * @param address Адрес сервера
 * @param port Порт сервера
 * @return Дескриптор установленного сокета
 * @throw runtime_error При ошибках создания сокета, установки таймаута или подключения
 * 
 * Создает TCP-сокет, устанавливает таймаут на прием данных, преобразует адрес
 * и устанавливает соединение с сервером.
 */
int NetworkClient::connectToServer(const string& address, int port) {
    sock = socket(AF_INET, SOCK_STREAM, 0);
    if (sock < 0) {
        handleNetworkError("Ошибка создания сокета");
    }
    // Установка таймаута на прием данных
    if (setsockopt(sock, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout)) < 0) {
        close(sock);
        sock = -1;
        handleNetworkError("Ошибка установки таймаута");
    }
    
    struct sockaddr_in serverAddr;
    memset(&serverAddr, 0, sizeof(serverAddr));
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(port);
    
    // Преобразование адреса
    if (inet_pton(AF_INET, address.c_str(), &serverAddr.sin_addr) <= 0) {
        close(sock);
        sock = -1;
        throw runtime_error("Некорректный адрес сервера: " + address);
    }
    
    // Установка соединения
    if (connect(sock, (struct sockaddr*)&serverAddr, sizeof(serverAddr)) < 0) {
        close(sock);
        sock = -1;
        handleNetworkError("Ошибка подключения к серверу");
    }
    return sock;
}

/**
 * @brief Выполнить аутентификацию на сервере
 * @param sock Дескриптор сокета
 * @param login Логин пользователя
 * @param password Пароль пользователя
 * @return true если аутентификация успешна, false в противном случае
 * @throw runtime_error При ошибках сетевого взаимодействия
 * 
 * Процесс аутентификации:
 * 1. Генерируется случайная соль
 * 2. Вычисляется SHA-224 хэш от конкатенации соли и пароля
 * 3. Формируется сообщение в формате "логин+соль+хэш"
 * 4. Сообщение отправляется на сервер
 * 5. Ожидается ответ "OK" от сервера
 */
bool NetworkClient::authenticate(int sock, const string& login, const string& password) {
    // Генерация соли
    string saltHex = CryptoUtils::generateSalt();
    cout << "  Соль: " << saltHex << "\n";
    // Вычисление хэша
    string hashHex = CryptoUtils::computeSHA224(saltHex, password);
    cout << "  Хэш: " << hashHex << "\n";
    // Формирование сообщения аутентификации
    string authMessage = login + saltHex + hashHex;
    cout << "  Сообщение аутентификации: " << authMessage << "\n";
    // Отправка сообщения
    ssize_t sent = send(sock, authMessage.c_str(), authMessage.length(), 0);
    if (sent < 0) {
        handleNetworkError("Ошибка отправки аутентификационного сообщения");
    }
    // Получение ответа от сервера
    char response[4] = {0};
    ssize_t bytesReceived = recv(sock, response, 3, 0);
    if (bytesReceived < 0) {
        handleNetworkError("Ошибка получения ответа аутентификации");
    }
    response[bytesReceived] = '\0';
    return string(response) == "OK";
}

/**
 * @brief Обмен данными с сервером
 * @param sock Дескриптор сокета
 * @param vectors Векторные данные для отправки
 * @return Вектор результатов вычислений для каждого отправленного вектора
 * @throw runtime_error При ошибках отправки или приема данных
 * 
 * Процесс обмена данными:
 * 1. Отправка количества векторов (little-endian)
 * 2. Для каждого вектора:
 *    a. Отправка размера вектора (little-endian)
 *    b. Отправка всех элементов вектора (little-endian)
 *    c. Получение результата вычислений для вектора (little-endian)
 * 3. Возврат всех полученных результатов
 */
vector<int64_t> NetworkClient::exchangeData(int sock, const VectorData& vectors) {
    vector<int64_t> results;
    
    // Отправка количества векторов (little-endian)
    uint32_t vectorCount = vectors.getVectorCount();
    cout << "  Отправка количества векторов: " << vectorCount 
         << " (little-endian: 0x" << hex << htole32(vectorCount) << dec << ")\n";
    if (!sendLittleEndian(vectorCount, sock)) {
        handleNetworkError("Ошибка отправки количества векторов");
    }
    
    // Отправка каждого вектора
    for (size_t i = 0; i < vectorCount; ++i) {
        vector<int64_t> currentVector = vectors.getVector(i);
        
        // Отправка размера вектора (little-endian)
        uint32_t vectorSize = currentVector.size();
        cout << "  Вектор " << (i+1) << ", размер: " << vectorSize
             << " (little-endian: 0x" << hex << htole32(vectorSize) << dec << ")\n";
        
        if (!sendLittleEndian(vectorSize, sock)) {
            handleNetworkError("Ошибка отправки размера вектора " + to_string(i+1));
        }
        
        // Отправка значений вектора (little-endian для каждого элемента)
        for (int64_t value : currentVector) {
            if (!sendLittleEndian(value, sock)) {
                handleNetworkError("Ошибка отправки значения вектора " + to_string(i+1));
            }
        }
        
        // Получение результата в little-endian
        try {
            int64_t result = receiveLittleEndianInt64(sock);
            results.push_back(result);
            cout << "  Получен результат для вектора " << (i+1) << ": " << result << "\n";
        } catch (const runtime_error& e) {
            throw runtime_error("Ошибка получения результата для вектора " + 
                              to_string(i+1) + ": " + e.what());
        }
    }
    return results;
}

/**
 * @brief Закрыть соединение
 * @param sock Дескриптор сокета для закрытия
 */
void NetworkClient::closeConnection(int sock) {
    if (sock != -1) {
        close(sock);
        this->sock = -1;
    }
}

/**
 * @brief Реализация класса ErrorHandler
 */

/**
 * @brief Обработать ошибку работы с файлом
 * @param error Сообщение об ошибке
 */
void ErrorHandler::handleFileError(const string& error) {
    cerr << "Ошибка файла: " << error << "\n";
}

/**
 * @brief Обработать сетевую ошибку
 * @param error Сообщение об ошибке
 */
void ErrorHandler::handleNetworkError(const string& error) {
    cerr << "Ошибка сети: " << error << "\n";
}

/**
 * @brief Обработать ошибку аутентификации
 * @param error Сообщение об ошибке
 */
void ErrorHandler::handleAuthenticationError(const string& error) {
    cerr << "Ошибка аутентификации: " << error << "\n";
}

/**
 * @brief Обработать общую ошибку
 * @param error Сообщение об ошибке
 */
void ErrorHandler::handleGenericError(const string& error) {
    cerr << "Ошибка: " << error << "\n";
}

/**
 * @brief Записать сообщение об ошибке в лог
 * @param message Сообщение для логирования
 */
void ErrorHandler::logError(const string& message) {
    cerr << "[ERROR] " << message << "\n";
}

/**
 * @brief Реализация класса ClientApplication
 */

/**
 * @brief Инициализация приложения
 * 
 * Выводит информацию о параметрах запуска приложения для отладки и логирования.
 */
void ClientApplication::initialize() {
    cout << "Клиент запущен с параметрами:\n"
         << " Сервер: " << params.getServerAddress() << ":" << params.getServerPort() << "\n"
         << " Входной файл: " << params.getInputFile() << "\n"
         << " Выходной файл: " << params.getOutputFile() << "\n"
         << " Файл аутентификации: " << params.getAuthFile() << "\n\n";
}

/**
 * @brief Обработать аутентификацию
 * 
 * Читает данные аутентификации из файла, указанного в параметрах.
 * Выводит информацию о логине для отладки.
 * @throw runtime_error При ошибках чтения файла аутентификации
 */
void ClientApplication::processAuthentication() {
    cout << "Чтение данных аутентификации...\n";
    authData = ConfigReader::readAuthData(params.getAuthFile());
    cout << "  Логин: " << authData.getLogin() << "\n";
}

/**
 * @brief Обработать обмен данными с сервером
 * 
 * Основной метод, который управляет всей последовательностью работы с сервером:
 * 1. Чтение векторных данных из входного файла
 * 2. Подключение к серверу
 * 3. Аутентификация
 * 4. Отправка данных и получение результатов
 * 5. Закрытие соединения
 * @throw runtime_error При ошибках сетевого взаимодействия или аутентификации
 */
void ClientApplication::processDataExchange() {
    cout << "Чтение векторов из файла...\n";
    vectors = FileReader::readVectors(params.getInputFile());
    cout << "Прочитано векторов: " << vectors.getVectorCount() << "\n";
    for (size_t i = 0; i < vectors.getVectorCount(); ++i) {
        cout << "  Вектор " << (i+1) << ": " << vectors.getVector(i).size() << " элементов\n";
    }
    cout << "\nПодключение к серверу...\n";
    NetworkClient networkClient;
    int sock = networkClient.connectToServer(params.getServerAddress(), params.getServerPort());
    cout << "Соединение установлено\n";
    
    cout << "Аутентификация...\n";
    if (!networkClient.authenticate(sock, authData.getLogin(), authData.getPassword())) {
        networkClient.closeConnection(sock);
        throw runtime_error("Ошибка аутентификации: сервер вернул ERR");
    }
    cout << "Аутентификация успешна\n";
    
    cout << "Отправка данных на сервер...\n";
    results = networkClient.exchangeData(sock, vectors);
    cout << "Получено результатов: " << results.size() << "\n";
    
    networkClient.closeConnection(sock);
    cout << "\nСоединение закрыто\n";
}

/**
 * @brief Сохранить результаты
 * 
 * Записывает полученные результаты в выходной файл в бинарном формате.
 * @throw runtime_error При ошибках записи файла
 */
void ClientApplication::saveResults() {
    cout << "Запись результатов в файл...\n";
    ResultWriter::writeResults(params.getOutputFile(), results);
    cout << "Результаты записаны в: " << params.getOutputFile() << "\n";
}

/**
 * @brief Очистка ресурсов
 * 
 * Освобождает ресурсы при завершении работы приложения.
 * В текущей реализации не выполняет действий, но оставлена для будущего расширения.
 */
void ClientApplication::cleanup() {
    // Очистка ресурсов при необходимости
}

/**
 * @brief Запустить приложение
 * @param argc Количество аргументов командной строки
 * @param argv Массив аргументов командной строки
 * @return 0 при успешном выполнении, 1 при ошибке
 * 
 * Основной метод, координирующий выполнение всех этапов работы приложения:
 * 1. Разбор параметров командной строки
 * 2. Показ справки если запрошено
 * 3. Инициализация
 * 4. Аутентификация
 * 5. Обмен данными с сервером
 * 6. Сохранение результатов
 * 7. Очистка ресурсов
 * 8. Вывод результатов
 * 
 * Все исключения перехватываются и обрабатываются с выводом сообщения об ошибке.
 */
int ClientApplication::run(int argc, char* argv[]) {
    try {
        // Разбор параметров командной строки
        params = CommandLineParser::parse(argc, argv);
        // Показать справку, если запрошено
        if (params.isShowHelp() || argc == 1) {
            CommandLineParser::showHelp();
            return 0;
        }
        
        initialize();
        processAuthentication();
        processDataExchange();
        saveResults();
        cleanup();
        // Вывод результатов
        cout << "\nРезультаты вычислений:\n";
        for (size_t i = 0; i < results.size(); ++i) {
            cout << "  Вектор " << (i+1) << ": " << results[i] << "\n";
        }
        cout << "\nРабота клиента завершена успешно!\n";
        return 0;
    } catch (const exception& e) {
        ErrorHandler::handleGenericError(e.what());
        return 1;
    }
}

/**
 * @brief Главная функция программы
 * @param argc Количество аргументов командной строки
 * @param argv Массив аргументов командной строки
 * @return Код возврата приложения (0 - успех, 1 - ошибка)
 * 
 * Создает экземпляр ClientApplication и запускает его.
 * Условная компиляция для возможности тестирования без main.
 */
#ifndef UNIT_TEST
int main(int argc, char* argv[]) {
    ClientApplication app;
    return app.run(argc, argv);
}
#endif
