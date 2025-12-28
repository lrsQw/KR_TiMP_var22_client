/** @file
 * @author Киреев Д.В.
 * @version 1.0
 * @date 22.12.2025
 * @copyright ИБСТ ПГУ
 * @brief Заголовочный файл для модуля клиента сетевого приложения векторных вычислений
 */

#ifndef CLIENT_H
#define CLIENT_H

#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <cstring>
#include <cstdlib>
#include <cstdint>
#include <stdexcept>
#include <algorithm>
#include <getopt.h>
#include <unistd.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <netdb.h>
#include <endian.h>
#include <memory>
#include <sstream>
#include <limits>
#include <cryptopp/hex.h>
#include <cryptopp/sha.h>
#include <cryptopp/osrng.h>

using namespace std;
namespace CPP = CryptoPP;

/**
 * @brief Константы, используемые в приложении
 */
const int DEFAULT_PORT = 33333;        ///< Порт сервера по умолчанию
const string DEFAULT_AUTH_FILE = ".config/vclient.conf"; ///< Файл аутентификации по умолчанию
const size_t SALT_BITS = 64;           ///< Размер соли в битах
const size_t SALT_HEX_LEN = 16;        ///< Длина шестнадцатеричного представления соли

/**
 * @brief Структура для хранения параметров командной строки
 * 
 * Содержит все параметры, которые могут быть переданы приложению через командную строку.
 * Используется для конфигурации поведения клиента.
 */
struct ClientParams {
    string serverAddress;      ///< Адрес сервера для подключения
    int serverPort = DEFAULT_PORT; ///< Порт сервера (по умолчанию 33333)
    string inputFile;          ///< Входной файл с векторами
    string outputFile;         ///< Выходной файл для результатов
    string authFile = DEFAULT_AUTH_FILE; ///< Файл с данными аутентификации
    bool showHelp = false;     ///< Флаг отображения справки
    
    /**
     * @brief Получить адрес сервера
     * @return Адрес сервера в виде строки
     */
    string getServerAddress() const { return serverAddress; }
    
    /**
     * @brief Получить порт сервера
     * @return Номер порта
     */
    int getServerPort() const { return serverPort; }
    
    /**
     * @brief Получить имя входного файла
     * @return Имя входного файла
     */
    string getInputFile() const { return inputFile; }
    
    /**
     * @brief Получить имя выходного файла
     * @return Имя выходного файла
     */
    string getOutputFile() const { return outputFile; }
    
    /**
     * @brief Получить имя файла аутентификации
     * @return Имя файла аутентификации
     */
    string getAuthFile() const { return authFile; }
    
    /**
     * @brief Проверить, нужно ли отображать справку
     * @return true если нужно отобразить справку, false в противном случае
     */
    bool isShowHelp() const { return showHelp; }
};

/**
 * @brief Структура для хранения данных аутентификации
 * 
 * Содержит логин и пароль пользователя, загруженные из файла конфигурации.
 */
struct AuthData {
    string login;    ///< Логин пользователя
    string password; ///< Пароль пользователя
    
    /**
     * @brief Получить логин пользователя
     * @return Логин пользователя
     */
    string getLogin() const { return login; }
    
    /**
     * @brief Получить пароль пользователя
     * @return Пароль пользователя
     */
    string getPassword() const { return password; }
    
    /**
     * @brief Установить логин пользователя
     * @param l Новый логин пользователя
     */
    void setLogin(const string& l) { login = l; }
    
    /**
     * @brief Установить пароль пользователя
     * @param p Новый пароль пользователя
     */
    void setPassword(const string& p) { password = p; }
};

/**
 * @brief Структура для хранения векторных данных
 * 
 * Содержит коллекцию векторов, каждый из которых представляет собой массив 64-битных целых чисел.
 * Используется для хранения входных данных и передачи их на сервер.
 */
struct VectorData {
    vector<vector<int64_t>> vectors; ///< Коллекция векторов
    
    /**
     * @brief Получить все векторы
     * @return Коллекция векторов
     */
    vector<vector<int64_t>> getVectors() const { return vectors; }
    
    /**
     * @brief Получить количество векторов
     * @return Количество векторов в коллекции
     */
    size_t getVectorCount() const { return vectors.size(); }
    
    /**
     * @brief Добавить вектор в коллекцию
     * @param vec Вектор для добавления
     */
    void addVector(const vector<int64_t>& vec) { vectors.push_back(vec); }
    
    /**
     * @brief Получить вектор по индексу
     * @param index Индекс вектора (начиная с 0)
     * @return Вектор по указанному индексу или пустой вектор если индекс невалиден
     */
    vector<int64_t> getVector(size_t index) const { 
        return (index < vectors.size()) ? vectors[index] : vector<int64_t>(); 
    }
};

/**
 * @brief Класс для разбора командной строки
 * 
 * Обрабатывает аргументы командной строки и извлекает параметры запуска приложения.
 * Поддерживает как короткие (-a), так и длинные (--address) опции.
 */
class CommandLineParser {
public:
    /**
     * @brief Разобрать аргументы командной строки
     * @param argc Количество аргументов
     * @param argv Массив аргументов
     * @return Структура ClientParams с извлеченными параметрами
     * @throw runtime_error При некорректных аргументах или отсутствии обязательных параметров
     */
    static ClientParams parse(int argc, char* argv[]);
    
    /**
     * @brief Отобразить справку по использованию программы
     * 
     * Выводит в стандартный вывод информацию о доступных опциях и примерах использования.
     */
    static void showHelp();
};

/**
 * @brief Класс для чтения конфигурационных файлов
 * 
 * Читает файлы аутентификации в формате "логин:пароль" и извлекает данные для входа.
 */
class ConfigReader {
public:
    /**
     * @brief Прочитать данные аутентификации из файла
     * @param filename Имя файла с данными аутентификации
     * @return Структура AuthData с логином и паролем
     * @throw runtime_error При ошибках открытия файла или неверном формате
     */
    static AuthData readAuthData(const string& filename);
    
private:
    /**
     * @brief Проверить формат строки аутентификации
     * @param line Строка для проверки
     * @return true если строка содержит двоеточие, false в противном случае
     */
    static bool validateAuthFormat(const string& line);
};

/**
 * @brief Класс для криптографических операций
 * 
 * Выполняет криптографические операции, включая генерацию соли и вычисление хэша SHA-224.
 * Используется для аутентификации на сервере.
 */
class CryptoUtils {
public:
    /**
     * @brief Сгенерировать случайную соль
     * @return Соль в шестнадцатеричном формате (16 символов в верхнем регистре)
     */
    static string generateSalt();
    
    /**
     * @brief Вычислить хэш SHA-224 от конкатенации соли и пароля
     * @param saltHex Соль в шестнадцатеричном формате
     * @param password Пароль пользователя
     * @return Хэш SHA-224 в шестнадцатеричном формате (верхний регистр)
     */
    static string computeSHA224(const string& saltHex, const string& password);
    
private:
    /**
     * @brief Обеспечить определенную длину шестнадцатеричной строки
     * @param hex Исходная шестнадцатеричная строка
     * @param length Требуемая длина
     * @return Шестнадцатеричная строка заданной длины (с добавлением нулей слева или обрезкой)
     */
    static string ensureHexLength(const string& hex, size_t length);
    
    /**
     * @brief Преобразовать строку в верхний регистр
     * @param str Исходная строка
     * @return Строка в верхнем регистре
     */
    static string toUpperCase(const string& str);
};

/**
 * @brief Класс для работы с файлами данных
 * 
 * Читает векторные данные из текстовых файлов в формате:
 * - Первая строка: количество векторов
 * - Для каждого вектора: размер вектора, затем значения через пробел
 */
class FileReader {
public:
    /**
     * @brief Прочитать векторы из файла
     * @param filename Имя входного файла
     * @return Структура VectorData с прочитанными векторами
     * @throw runtime_error При ошибках открытия файла или неверном формате
     */
    static VectorData readVectors(const string& filename);
    
private:
    /**
     * @brief Разобрать строку с векторными данными
     * @param line Строка для разбора
     * @return Вектор 64-битных целых чисел
     */
    static vector<int64_t> parseVector(const string& line);
    
    /**
     * @brief Проверить формат файла
     * @param filename Имя файла для проверки
     * @return true если файл можно открыть, false в противном случае
     */
    static bool validateFileFormat(const string& filename);
};

/**
 * @brief Класс для записи результатов
 * 
 * Записывает результаты вычислений в бинарный файл в формате little-endian.
 */
class ResultWriter {
public:
    /**
     * @brief Записать результаты в файл
     * @param filename Имя выходного файла
     * @param results Вектор результатов для записи
     * @throw runtime_error При ошибках создания файла
     */
    static void writeResults(const string& filename, const vector<int64_t>& results);
    
private:
    /**
     * @brief Записать 32-битное значение в формате little-endian
     * @param value Значение для записи
     * @param file Поток файла для записи
     */
    static void writeLittleEndian(uint32_t value, ofstream& file);
    
    /**
     * @brief Записать 64-битное значение в формате little-endian
     * @param value Значение для записи
     * @param file Поток файла для записи
     */
    static void writeLittleEndian(int64_t value, ofstream& file);
};

/**
 * @brief Класс для сетевого взаимодействия
 * 
 * Управляет сетевым соединением с сервером, включая установку соединения,
 * аутентификацию, отправку данных и получение результатов.
 */
class NetworkClient {
private:
    int sock;                       ///< Дескриптор сокета
    struct timeval timeout;         ///< Таймаут для сетевых операций
    
    /**
     * @brief Отправить 32-битное значение в формате little-endian
     * @param value Значение для отправки
     * @param sock Дескриптор сокета
     * @return true если отправка успешна, false в противном случае
     */
    bool sendLittleEndian(uint32_t value, int sock);
    
    /**
     * @brief Отправить 64-битное значение в формате little-endian
     * @param value Значение для отправки
     * @param sock Дескриптор сокета
     * @return true если отправка успешна, false в противном случае
     */
    bool sendLittleEndian(int64_t value, int sock);
    
    /**
     * @brief Получить 64-битное значение в формате little-endian
     * @param sock Дескриптор сокета
     * @return Полученное значение
     * @throw runtime_error При ошибках приема или неполных данных
     */
    int64_t receiveLittleEndianInt64(int sock);
    
    /**
     * @brief Обработать сетевую ошибку
     * @param error Описание ошибки
     * @throw runtime_error с комбинированным сообщением об ошибке
     */
    void handleNetworkError(const string& error);
    
public:
    /**
     * @brief Конструктор по умолчанию
     * Инициализирует дескриптор сокета и устанавливает таймаут.
     */
    NetworkClient();
    
    /**
     * @brief Деструктор
     * Закрывает сокет если он был открыт.
     */
    ~NetworkClient();
    
    /**
     * @brief Подключиться к серверу
     * @param address Адрес сервера
     * @param port Порт сервера
     * @return Дескриптор установленного сокета
     * @throw runtime_error При ошибках создания сокета, установки таймаута или подключения
     */
    int connectToServer(const string& address, int port);
    
    /**
     * @brief Выполнить аутентификацию на сервере
     * @param sock Дескриптор сокета
     * @param login Логин пользователя
     * @param password Пароль пользователя
     * @return true если аутентификация успешна, false в противном случае
     * @throw runtime_error При ошибках сетевого взаимодействия
     */
    bool authenticate(int sock, const string& login, const string& password);
    
    /**
     * @brief Обмен данными с сервером
     * @param sock Дескриптор сокета
     * @param vectors Векторные данные для отправки
     * @return Вектор результатов вычислений для каждого отправленного вектора
     * @throw runtime_error При ошибках отправки или приема данных
     */
    vector<int64_t> exchangeData(int sock, const VectorData& vectors);
    
    /**
     * @brief Закрыть соединение
     * @param sock Дескриптор сокета для закрытия
     */
    void closeConnection(int sock);
};

/**
 * @brief Класс для обработки ошибок
 * 
 * Предоставляет статические методы для обработки различных типов ошибок
 * с выводом соответствующих сообщений в стандартный поток ошибок.
 */
class ErrorHandler {
public:
    /**
     * @brief Обработать ошибку работы с файлом
     * @param error Сообщение об ошибке
     */
    static void handleFileError(const string& error);
    
    /**
     * @brief Обработать сетевую ошибку
     * @param error Сообщение об ошибке
     */
    static void handleNetworkError(const string& error);
    
    /**
     * @brief Обработать ошибку аутентификации
     * @param error Сообщение об ошибке
     */
    static void handleAuthenticationError(const string& error);
    
    /**
     * @brief Обработать общую ошибку
     * @param error Сообщение об ошибке
     */
    static void handleGenericError(const string& error);
    
    /**
     * @brief Записать сообщение об ошибке в лог
     * @param message Сообщение для логирования
     */
    static void logError(const string& message);
};

/**
 * @brief Главный класс приложения
 * 
 * Координирует работу всех компонентов приложения: разбор параметров,
 * чтение данных, сетевой обмен, сохранение результатов.
 */
class ClientApplication {
private:
    ClientParams params;        ///< Параметры приложения
    AuthData authData;          ///< Данные аутентификации
    VectorData vectors;         ///< Входные векторные данные
    vector<int64_t> results;    ///< Результаты вычислений
    
    /**
     * @brief Инициализация приложения
     * Выводит информацию о параметрах запуска.
     */
    void initialize();
    
    /**
     * @brief Обработать аутентификацию
     * Читает данные аутентификации из файла.
     * @throw runtime_error При ошибках чтения файла аутентификации
     */
    void processAuthentication();
    
    /**
     * @brief Обработать обмен данными с сервером
     * Подключается к серверу, выполняет аутентификацию, отправляет данные и получает результаты.
     * @throw runtime_error При ошибках сетевого взаимодействия или аутентификации
     */
    void processDataExchange();
    
    /**
     * @brief Сохранить результаты
     * Записывает полученные результаты в выходной файл.
     * @throw runtime_error При ошибках записи файла
     */
    void saveResults();
    
    /**
     * @brief Очистка ресурсов
     * Освобождает ресурсы при завершении работы.
     */
    void cleanup();
    
public:
    /**
     * @brief Конструктор по умолчанию
     */
    ClientApplication() = default;
    
    /**
     * @brief Запустить приложение
     * @param argc Количество аргументов командной строки
     * @param argv Массив аргументов командной строки
     * @return 0 при успешном выполнении, 1 при ошибке
     */
    int run(int argc, char* argv[]);
};

#endif
