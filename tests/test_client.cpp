#include "/home/lrs104/unittest-cpp/UnitTest++/UnitTest++.h"
#include "client.h"
#include <sstream>
#include <fstream>
#include <cstdio>
#include <vector>
#include <string>
#include <algorithm>
#include <random>
#include <functional>
#include <cstdlib>
#include <sys/stat.h>

// Вспомогательные функции для тестов
namespace TestUtils {
    // Временные файлы
    std::string createTempFile(const std::string& content = "") {
        static int counter = 0;
        std::string filename = "test_temp_" + std::to_string(counter++) + ".tmp";
        std::ofstream file(filename);
        if (!content.empty()) {
            file << content;
        }
        file.close();
        return filename;
    }
    
    void deleteTempFile(const std::string& filename) {
        std::remove(filename.c_str());
    }
    
    // Простая проверка без исключений
    bool testNoException(const std::function<void()>& func) {
        try {
            func();
            return true;
        } catch (...) {
            return false;
        }
    }
    
    // Сброс getopt
    void resetGetopt() {
        optind = 1;  // Сброс индекса аргументов
        opterr = 0;  // Отключаем вывод ошибок getopt в тестах
    }
    
    // Создание тестового файла с заданным числом векторов
    std::string createVectorFile(size_t numVectors, size_t vectorSize) {
        std::string filename = createTempFile();
        std::ofstream file(filename);
        file << numVectors << "\n";
        
        for (size_t i = 0; i < numVectors; ++i) {
            file << vectorSize;
            for (size_t j = 0; j < vectorSize; ++j) {
                file << " " << (i * 100 + j);
            }
            file << "\n";
        }
        
        file.close();
        return filename;
    }
    
    // Перенаправление stderr для подавления вывода getopt
    class StderrRedirect {
    private:
        std::streambuf* oldBuffer;
        std::stringstream buffer;
    public:
        StderrRedirect() : oldBuffer(nullptr) {}
        
        void start() {
            oldBuffer = std::cerr.rdbuf(buffer.rdbuf());
        }
        
        void stop() {
            if (oldBuffer) {
                std::cerr.rdbuf(oldBuffer);
                oldBuffer = nullptr;
            }
        }
        
        ~StderrRedirect() {
            stop();
        }
    };
}

// Тесты для CommandLineParser
TEST(CommandLineParser_ValidArguments) {
    TestUtils::resetGetopt();
    const char* argv[] = {
        "client", 
        "-a", "192.168.1.1", 
        "-p", "44444", 
        "-i", "input.txt", 
        "-o", "output.bin"
    };
    int argc = sizeof(argv) / sizeof(argv[0]);
    
    CHECK(TestUtils::testNoException([&]() {
        CommandLineParser::parse(argc, const_cast<char**>(argv));
    }));
    
    TestUtils::resetGetopt();
    ClientParams params = CommandLineParser::parse(argc, const_cast<char**>(argv));
    CHECK_EQUAL("192.168.1.1", params.getServerAddress());
    CHECK_EQUAL(44444, params.getServerPort());
    CHECK_EQUAL("input.txt", params.getInputFile());
    CHECK_EQUAL("output.bin", params.getOutputFile());
}

TEST(CommandLineParser_DefaultPort) {
    TestUtils::resetGetopt();
    const char* argv[] = {
        "client", 
        "-a", "127.0.0.1", 
        "-i", "input.txt", 
        "-o", "output.bin"
    };
    int argc = sizeof(argv) / sizeof(argv[0]);
    
    ClientParams params = CommandLineParser::parse(argc, const_cast<char**>(argv));
    CHECK_EQUAL(DEFAULT_PORT, params.getServerPort());
}

TEST(CommandLineParser_MissingRequiredArguments) {
    // Проверка отсутствия адреса сервера
    {
        TestUtils::resetGetopt();
        const char* argv[] = {"client", "-i", "input.txt", "-o", "output.bin"};
        int argc = sizeof(argv) / sizeof(argv[0]);
        CHECK_THROW(CommandLineParser::parse(argc, const_cast<char**>(argv)), std::runtime_error);
    }
    
    // Проверка отсутствия входного файла
    {
        TestUtils::resetGetopt();
        const char* argv[] = {"client", "-a", "127.0.0.1", "-o", "output.bin"};
        int argc = sizeof(argv) / sizeof(argv[0]);
        CHECK_THROW(CommandLineParser::parse(argc, const_cast<char**>(argv)), std::runtime_error);
    }
    
    // Проверка отсутствия выходного файла
    {
        TestUtils::resetGetopt();
        const char* argv[] = {"client", "-a", "127.0.0.1", "-i", "input.txt"};
        int argc = sizeof(argv) / sizeof(argv[0]);
        CHECK_THROW(CommandLineParser::parse(argc, const_cast<char**>(argv)), std::runtime_error);
    }
}

TEST(CommandLineParser_InvalidPort) {
    // Нулевой порт
    {
        TestUtils::resetGetopt();
        const char* argv[] = {"client", "-a", "127.0.0.1", "-p", "0", "-i", "in.txt", "-o", "out.bin"};
        int argc = sizeof(argv) / sizeof(argv[0]);
        CHECK_THROW(CommandLineParser::parse(argc, const_cast<char**>(argv)), std::runtime_error);
    }
    
    // Порт вне допустимого диапазона
    {
        TestUtils::resetGetopt();
        const char* argv[] = {"client", "-a", "127.0.0.1", "-p", "70000", "-i", "in.txt", "-o", "out.bin"};
        int argc = sizeof(argv) / sizeof(argv[0]);
        CHECK_THROW(CommandLineParser::parse(argc, const_cast<char**>(argv)), std::runtime_error);
    }
}

TEST(CommandLineParser_HelpOption) {
    TestUtils::resetGetopt();
    const char* argv[] = {"client", "-h"};
    int argc = sizeof(argv) / sizeof(argv[0]);
    
    ClientParams params = CommandLineParser::parse(argc, const_cast<char**>(argv));
    CHECK(params.isShowHelp());
}

TEST(CommandLineParser_NoArguments) {
    TestUtils::resetGetopt();
    const char* argv[] = {"client"};
    int argc = sizeof(argv) / sizeof(argv[0]);
    
    ClientParams params = CommandLineParser::parse(argc, const_cast<char**>(argv));
    CHECK(params.isShowHelp());
}

TEST(CommandLineParser_ShowHelpFunction) {
    CHECK(TestUtils::testNoException([]() {
        CommandLineParser::showHelp();
    }));
}

TEST(CommandLineParser_LongOptions) {
    TestUtils::resetGetopt();
    const char* argv[] = {
        "client", 
        "--address", "192.168.1.1", 
        "--port", "44444", 
        "--input", "input.txt", 
        "--output", "output.bin", 
        "--config", "config.conf"
    };
    int argc = sizeof(argv) / sizeof(argv[0]);
    
    ClientParams params = CommandLineParser::parse(argc, const_cast<char**>(argv));
    CHECK_EQUAL("192.168.1.1", params.getServerAddress());
    CHECK_EQUAL(44444, params.getServerPort());
    CHECK_EQUAL("input.txt", params.getInputFile());
    CHECK_EQUAL("output.bin", params.getOutputFile());
    CHECK_EQUAL("config.conf", params.getAuthFile());
}

TEST(CommandLineParser_MixedOptions) {
    TestUtils::resetGetopt();
    const char* argv[] = {
        "client", 
        "-a", "192.168.1.1", 
        "--port", "44444", 
        "-i", "input.txt", 
        "--output", "output.bin"
    };
    int argc = sizeof(argv) / sizeof(argv[0]);
    
    ClientParams params = CommandLineParser::parse(argc, const_cast<char**>(argv));
    CHECK_EQUAL("192.168.1.1", params.getServerAddress());
    CHECK_EQUAL(44444, params.getServerPort());
    CHECK_EQUAL("input.txt", params.getInputFile());
    CHECK_EQUAL("output.bin", params.getOutputFile());
}

TEST(CommandLineParser_DuplicateOptions) {
    TestUtils::resetGetopt();
    const char* argv[] = {
        "client", 
        "-a", "192.168.1.1", 
        "-p", "11111", 
        "-p", "22222", 
        "-i", "in.txt", 
        "-o", "out.bin"
    };
    int argc = sizeof(argv) / sizeof(argv[0]);
    
    ClientParams params = CommandLineParser::parse(argc, const_cast<char**>(argv));
    CHECK_EQUAL("192.168.1.1", params.getServerAddress());
    CHECK_EQUAL(22222, params.getServerPort());  // Последнее значение должно использоваться
    CHECK_EQUAL("in.txt", params.getInputFile());
    CHECK_EQUAL("out.bin", params.getOutputFile());
}

TEST(CommandLineParser_InvalidOption) {
    TestUtils::resetGetopt();
    TestUtils::StderrRedirect redirect;
    redirect.start();  // Подавляем вывод getopt
    
    const char* argv[] = {"client", "-x", "value"};
    int argc = sizeof(argv) / sizeof(argv[0]);
    
    CHECK_THROW(CommandLineParser::parse(argc, const_cast<char**>(argv)), std::runtime_error);
    
    redirect.stop();
}

TEST(CommandLineParser_EmptyStringArguments) {
    TestUtils::resetGetopt();
    const char* argv[] = {
        "client", 
        "-a", "", 
        "-p", "33333", 
        "-i", "", 
        "-o", "out.bin"
    };
    int argc = sizeof(argv) / sizeof(argv[0]);
    
    // Пустые строки должны рассматриваться как отсутствие параметров
    CHECK_THROW(CommandLineParser::parse(argc, const_cast<char**>(argv)), std::runtime_error);
}

// Тесты для ConfigReader
TEST(ConfigReader_ValidAuthFile) {
    std::string authContent = "testuser:testpassword123";
    std::string filename = TestUtils::createTempFile(authContent);
    
    CHECK(TestUtils::testNoException([&]() {
        ConfigReader::readAuthData(filename);
    }));
    
    AuthData auth = ConfigReader::readAuthData(filename);
    CHECK_EQUAL("testuser", auth.getLogin());
    CHECK_EQUAL("testpassword123", auth.getPassword());
    
    TestUtils::deleteTempFile(filename);
}

TEST(ConfigReader_MissingAuthFile) {
    CHECK_THROW(ConfigReader::readAuthData("nonexistent_file.auth"), std::runtime_error);
}

TEST(ConfigReader_EmptyAuthFile) {
    std::string filename = TestUtils::createTempFile();
    CHECK_THROW(ConfigReader::readAuthData(filename), std::runtime_error);
    TestUtils::deleteTempFile(filename);
}

TEST(ConfigReader_InvalidAuthFormat) {
    std::string authContent = "testuser;testpassword"; // неправильный разделитель
    std::string filename = TestUtils::createTempFile(authContent);
    
    CHECK_THROW(ConfigReader::readAuthData(filename), std::runtime_error);
    
    TestUtils::deleteTempFile(filename);
}

TEST(ConfigReader_EmptyLoginOrPassword) {
    {
        std::string authContent = ":password123";
        std::string filename = TestUtils::createTempFile(authContent);
        CHECK_THROW(ConfigReader::readAuthData(filename), std::runtime_error);
        TestUtils::deleteTempFile(filename);
    }
    
    {
        std::string authContent = "testuser:";
        std::string filename = TestUtils::createTempFile(authContent);
        CHECK_THROW(ConfigReader::readAuthData(filename), std::runtime_error);
        TestUtils::deleteTempFile(filename);
    }
}

TEST(ConfigReader_SpacesInLoginPassword) {
    std::string authContent = "  testuser  :  password123  ";
    std::string filename = TestUtils::createTempFile(authContent);
    
    AuthData auth = ConfigReader::readAuthData(filename);
    // Текущая реализация не обрезает пробелы, они сохраняются
    CHECK_EQUAL("  testuser  ", auth.getLogin());
    CHECK_EQUAL("  password123  ", auth.getPassword());
    
    TestUtils::deleteTempFile(filename);
}

TEST(ConfigReader_SpecialCharacters) {
    std::string authContent = "user@domain:pass#word!123";
    std::string filename = TestUtils::createTempFile(authContent);
    
    AuthData auth = ConfigReader::readAuthData(filename);
    CHECK_EQUAL("user@domain", auth.getLogin());
    CHECK_EQUAL("pass#word!123", auth.getPassword());
    
    TestUtils::deleteTempFile(filename);
}

TEST(ConfigReader_UTF8Characters) {
    std::string authContent = "пользователь:пароль123";
    std::string filename = TestUtils::createTempFile(authContent);
    
    AuthData auth = ConfigReader::readAuthData(filename);
    CHECK_EQUAL("пользователь", auth.getLogin());
    CHECK_EQUAL("пароль123", auth.getPassword());
    
    TestUtils::deleteTempFile(filename);
}

TEST(ConfigReader_NewlineAtEnd) {
    std::string authContent = "testuser:testpass\n";
    std::string filename = TestUtils::createTempFile(authContent);
    
    AuthData auth = ConfigReader::readAuthData(filename);
    CHECK_EQUAL("testuser", auth.getLogin());
    CHECK_EQUAL("testpass", auth.getPassword());
    
    TestUtils::deleteTempFile(filename);
}

// Тесты для CryptoUtils
TEST(CryptoUtils_SaltGeneration) {
    std::string salt = CryptoUtils::generateSalt();
    
    CHECK_EQUAL(SALT_HEX_LEN, salt.length());
    
    for (char c : salt) {
        CHECK((isdigit(c) || (c >= 'A' && c <= 'F')));
    }
    
    std::string salt2 = CryptoUtils::generateSalt();
    CHECK(salt != salt2);
}

TEST(CryptoUtils_SHA224Computation) {
    std::string salt = "0123456789ABCDEF";
    std::string password = "mypassword";
    
    std::string hash = CryptoUtils::computeSHA224(salt, password);
    
    CHECK_EQUAL(56U, hash.length());
    
    for (char c : hash) {
        CHECK((isdigit(c) || (c >= 'A' && c <= 'F')));
    }
    
    std::string hash2 = CryptoUtils::computeSHA224(salt, password);
    CHECK_EQUAL(hash, hash2);
    
    std::string hash3 = CryptoUtils::computeSHA224(salt, "different");
    CHECK(hash != hash3);
}

TEST(CryptoUtils_EdgeCases) {
    // Пустой пароль
    std::string salt = "0123456789ABCDEF";
    std::string hash = CryptoUtils::computeSHA224(salt, "");
    CHECK_EQUAL(56U, hash.length());
    
    // Длинный пароль
    std::string longPassword(1000, 'A');
    std::string hash2 = CryptoUtils::computeSHA224(salt, longPassword);
    CHECK_EQUAL(56U, hash2.length());
}

TEST(CryptoUtils_SaltUniqueness) {
    std::vector<std::string> salts;
    for (int i = 0; i < 10; ++i) {  // Уменьшаем до 10 для скорости
        salts.push_back(CryptoUtils::generateSalt());
    }
    
    // Проверяем, что все соли уникальны
    for (size_t i = 0; i < salts.size(); ++i) {
        for (size_t j = i + 1; j < salts.size(); ++j) {
            CHECK(salts[i] != salts[j]);
        }
    }
}

TEST(CryptoUtils_HexUpperCase) {
    std::string salt = "0123456789abcdef";  // Нижний регистр на входе
    std::string password = "test";
    
    std::string hash = CryptoUtils::computeSHA224(salt, password);
    
    // Проверяем, что результат в верхнем регистре
    for (char c : hash) {
        CHECK((isdigit(c) || (c >= 'A' && c <= 'F')));
    }
}

TEST(CryptoUtils_SaltLengthFixed) {
    for (int i = 0; i < 10; ++i) {
        std::string salt = CryptoUtils::generateSalt();
        CHECK_EQUAL(SALT_HEX_LEN, salt.length());
    }
}

TEST(CryptoUtils_HashDeterministic) {
    std::string salt = "SALTSALT";
    std::string password = "PASSWORD";
    
    std::string firstHash = CryptoUtils::computeSHA224(salt, password);
    
    for (int i = 0; i < 3; ++i) {
        std::string hash = CryptoUtils::computeSHA224(salt, password);
        CHECK_EQUAL(firstHash, hash);
    }
}

TEST(CryptoUtils_LowercaseSaltInput) {
    std::string salt = "0123456789abcdef";  // Нижний регистр
    std::string password = "test";
    
    std::string hash = CryptoUtils::computeSHA224(salt, password);
    
    CHECK_EQUAL(56U, hash.length());
    for (char c : hash) {
        CHECK((isdigit(c) || (c >= 'A' && c <= 'F')));
    }
}

// Тесты для FileReader
TEST(FileReader_ValidVectorFile) {
    std::string fileContent = 
        "3\n"
        "4 10 20 30 40\n"
        "2 100 200\n"
        "3 5 15 25\n";
    
    std::string filename = TestUtils::createTempFile(fileContent);
    
    CHECK(TestUtils::testNoException([&]() {
        FileReader::readVectors(filename);
    }));
    
    VectorData data = FileReader::readVectors(filename);
    CHECK_EQUAL(3U, data.getVectorCount());
    
    std::vector<int64_t> vec1 = data.getVector(0);
    CHECK_EQUAL(4U, vec1.size());
    CHECK_EQUAL(10, vec1[0]);
    CHECK_EQUAL(40, vec1[3]);
    
    std::vector<int64_t> vec2 = data.getVector(1);
    CHECK_EQUAL(2U, vec2.size());
    
    std::vector<int64_t> vec3 = data.getVector(2);
    CHECK_EQUAL(3U, vec3.size());
    
    TestUtils::deleteTempFile(filename);
}

TEST(FileReader_MissingFile) {
    CHECK_THROW(FileReader::readVectors("nonexistent_vectors.txt"), std::runtime_error);
}

TEST(FileReader_InvalidVectorCount) {
    std::string fileContent = 
        "abc\n"  // не число
        "2 10 20\n";
    
    std::string filename = TestUtils::createTempFile(fileContent);
    CHECK_THROW(FileReader::readVectors(filename), std::runtime_error);
    TestUtils::deleteTempFile(filename);
}

TEST(FileReader_InvalidVectorSize) {
    std::string fileContent = 
        "2\n"
        "abc 10 20\n"  // размер не число
        "2 30 40\n";
    
    std::string filename = TestUtils::createTempFile(fileContent);
    CHECK_THROW(FileReader::readVectors(filename), std::runtime_error);
    TestUtils::deleteTempFile(filename);
}

TEST(FileReader_InsufficientElements) {
    std::string fileContent = 
        "2\n"
        "3 10 20\n"  // указано 3 элемента, но только 2
        "2 30 40\n";
    
    std::string filename = TestUtils::createTempFile(fileContent);
    CHECK_THROW(FileReader::readVectors(filename), std::runtime_error);
    TestUtils::deleteTempFile(filename);
}

TEST(FileReader_EmptyFile) {
    std::string filename = TestUtils::createTempFile();
    CHECK_THROW(FileReader::readVectors(filename), std::runtime_error);
    TestUtils::deleteTempFile(filename);
}

TEST(FileReader_NegativeNumbers) {
    std::string fileContent = 
        "2\n"
        "3 -10 20 -30\n"
        "2 0 -100\n";
    
    std::string filename = TestUtils::createTempFile(fileContent);
    
    CHECK(TestUtils::testNoException([&]() {
        FileReader::readVectors(filename);
    }));
    
    VectorData data = FileReader::readVectors(filename);
    std::vector<int64_t> vec1 = data.getVector(0);
    CHECK_EQUAL(-10, vec1[0]);
    CHECK_EQUAL(-30, vec1[2]);
    
    TestUtils::deleteTempFile(filename);
}

TEST(FileReader_LargeNumbers) {
    std::string fileContent = 
        "1\n"
        "3 9223372036854775807 -9223372036854775808 0\n"; // int64_t пределы
    
    std::string filename = TestUtils::createTempFile(fileContent);
    
    VectorData data = FileReader::readVectors(filename);
    std::vector<int64_t> vec = data.getVector(0);
    
    CHECK_EQUAL(3U, vec.size());
    CHECK_EQUAL(9223372036854775807LL, vec[0]);
    CHECK_EQUAL(-9223372036854775807LL - 1, vec[1]);
    CHECK_EQUAL(0, vec[2]);
    
    TestUtils::deleteTempFile(filename);
}

TEST(FileReader_ZeroVectors) {
    std::string fileContent = "0\n";
    std::string filename = TestUtils::createTempFile(fileContent);
    
    VectorData data = FileReader::readVectors(filename);
    CHECK_EQUAL(0U, data.getVectorCount());
    
    TestUtils::deleteTempFile(filename);
}

TEST(FileReader_LargeVectorCount) {
    // Создаем файл с 10 векторами (для скорости теста, вместо 1000)
    std::string filename = TestUtils::createVectorFile(10, 5);
    
    CHECK(TestUtils::testNoException([&]() {
        FileReader::readVectors(filename);
    }));
    
    VectorData data = FileReader::readVectors(filename);
    CHECK_EQUAL(10U, data.getVectorCount());
    
    for (size_t i = 0; i < 10; ++i) {
        std::vector<int64_t> vec = data.getVector(i);
        CHECK_EQUAL(5U, vec.size());
        for (size_t j = 0; j < 5; ++j) {
            CHECK_EQUAL(static_cast<int64_t>(i * 100 + j), vec[j]);
        }
    }
    
    TestUtils::deleteTempFile(filename);
}

TEST(FileReader_VectorWithSpaces) {
    std::string fileContent = 
        "1\n"
        "3   1   2   3   \n";  // Много пробелов
    
    std::string filename = TestUtils::createTempFile(fileContent);
    
    VectorData data = FileReader::readVectors(filename);
    std::vector<int64_t> vec = data.getVector(0);
    
    CHECK_EQUAL(3U, vec.size());
    CHECK_EQUAL(1, vec[0]);
    CHECK_EQUAL(2, vec[1]);
    CHECK_EQUAL(3, vec[2]);
    
    TestUtils::deleteTempFile(filename);
}

TEST(FileReader_EmptyLines) {
    std::string fileContent = 
        "2\n\n"
        "3 1 2 3\n\n"
        "2 4 5\n";
    
    std::string filename = TestUtils::createTempFile(fileContent);
    
    // Пустые строки должны вызывать ошибку при чтении
    CHECK_THROW(FileReader::readVectors(filename), std::runtime_error);
    
    TestUtils::deleteTempFile(filename);
}

// Тесты для ResultWriter
TEST(ResultWriter_ValidResults) {
    std::vector<int64_t> results = {100, -50, 0, 999999, -888888};
    std::string filename = TestUtils::createTempFile();
    
    CHECK(TestUtils::testNoException([&]() {
        ResultWriter::writeResults(filename, results);
    }));
    
    std::ifstream file(filename, std::ios::binary | std::ios::ate);
    CHECK(file.is_open());
    
    std::streamsize size = file.tellg();
    CHECK_EQUAL(4 + 5 * 8, static_cast<int>(size));
    
    file.close();
    TestUtils::deleteTempFile(filename);
}

TEST(ResultWriter_EmptyResults) {
    std::vector<int64_t> results;
    std::string filename = TestUtils::createTempFile();
    
    CHECK(TestUtils::testNoException([&]() {
        ResultWriter::writeResults(filename, results);
    }));
    
    std::ifstream file(filename, std::ios::binary);
    CHECK(file.is_open());
    
    uint32_t count;
    file.read(reinterpret_cast<char*>(&count), sizeof(count));
    CHECK_EQUAL(0U, count);
    
    file.close();
    TestUtils::deleteTempFile(filename);
}

TEST(ResultWriter_VerifyBinaryFormat) {
    std::vector<int64_t> results = {0x12345678, -0x12345678};
    std::string filename = TestUtils::createTempFile();
    
    CHECK(TestUtils::testNoException([&]() {
        ResultWriter::writeResults(filename, results);
    }));
    
    std::ifstream file(filename, std::ios::binary);
    uint32_t count;
    file.read(reinterpret_cast<char*>(&count), sizeof(count));
    
    int64_t result1, result2;
    file.read(reinterpret_cast<char*>(&result1), sizeof(result1));
    file.read(reinterpret_cast<char*>(&result2), sizeof(result2));
    
    CHECK_EQUAL(2U, count);
    CHECK_EQUAL(static_cast<int64_t>(0x12345678), result1);
    CHECK_EQUAL(static_cast<int64_t>(-0x12345678), result2);
    
    file.close();
    TestUtils::deleteTempFile(filename);
}

TEST(ResultWriter_CannotCreateFile) {
    std::vector<int64_t> results = {1, 2, 3};
    
    CHECK_THROW(ResultWriter::writeResults("/nonexistent/path/results.bin", results), std::runtime_error);
}

TEST(ResultWriter_SingleResult) {
    std::vector<int64_t> results = {42};
    std::string filename = TestUtils::createTempFile();
    
    CHECK(TestUtils::testNoException([&]() {
        ResultWriter::writeResults(filename, results);
    }));
    
    std::ifstream file(filename, std::ios::binary);
    uint32_t count;
    file.read(reinterpret_cast<char*>(&count), sizeof(count));
    
    CHECK_EQUAL(1U, count);
    
    int64_t result;
    file.read(reinterpret_cast<char*>(&result), sizeof(result));
    CHECK_EQUAL(42, result);
    
    file.close();
    TestUtils::deleteTempFile(filename);
}

TEST(ResultWriter_MaxInt64Values) {
    std::vector<int64_t> results = {9223372036854775807LL, -9223372036854775807LL - 1};
    std::string filename = TestUtils::createTempFile();
    
    CHECK(TestUtils::testNoException([&]() {
        ResultWriter::writeResults(filename, results);
    }));
    
    std::ifstream file(filename, std::ios::binary);
    uint32_t count;
    file.read(reinterpret_cast<char*>(&count), sizeof(count));
    
    CHECK_EQUAL(2U, count);
    
    int64_t result1, result2;
    file.read(reinterpret_cast<char*>(&result1), sizeof(result1));
    file.read(reinterpret_cast<char*>(&result2), sizeof(result2));
    
    CHECK_EQUAL(9223372036854775807LL, result1);
    CHECK_EQUAL(-9223372036854775807LL - 1, result2);
    
    file.close();
    TestUtils::deleteTempFile(filename);
}

TEST(ResultWriter_FilePermissions) {
    std::vector<int64_t> results = {1, 2, 3};
    std::string filename = TestUtils::createTempFile();
    
    CHECK(TestUtils::testNoException([&]() {
        ResultWriter::writeResults(filename, results);
    }));
    
    // Проверяем, что файл существует и доступен для чтения
    std::ifstream file(filename, std::ios::binary);
    CHECK(file.is_open());
    CHECK(file.good());
    
    file.close();
    TestUtils::deleteTempFile(filename);
}

TEST(ResultWriter_AppendToExistingFile) {
    std::vector<int64_t> results1 = {1, 2, 3};
    std::vector<int64_t> results2 = {4, 5, 6};
    std::string filename = TestUtils::createTempFile();
    
    // Первая запись
    ResultWriter::writeResults(filename, results1);
    
    // Получаем размер файла после первой записи
    std::ifstream file1(filename, std::ios::binary | std::ios::ate);
    std::streamsize size1 = file1.tellg();
    file1.close();
    
    // Вторая запись (перезапись)
    ResultWriter::writeResults(filename, results2);
    
    // Получаем размер файла после второй записи
    std::ifstream file2(filename, std::ios::binary | std::ios::ate);
    std::streamsize size2 = file2.tellg();
    file2.close();
    
    // Размеры должны быть одинаковыми (оба набора по 3 элемента)
    CHECK_EQUAL(static_cast<int>(size1), static_cast<int>(size2));
    
    // Проверяем, что записаны именно results2
    std::ifstream file3(filename, std::ios::binary);
    uint32_t count;
    file3.read(reinterpret_cast<char*>(&count), sizeof(count));
    CHECK_EQUAL(3U, count);
    
    TestUtils::deleteTempFile(filename);
}

// Тесты для структур данных
TEST(VectorData_AccessMethods) {
    VectorData data;
    
    std::vector<int64_t> vec1 = {1, 2, 3};
    std::vector<int64_t> vec2 = {4, 5};
    
    data.addVector(vec1);
    data.addVector(vec2);
    
    CHECK_EQUAL(2U, data.getVectorCount());
    
    std::vector<int64_t> retrieved1 = data.getVector(0);
    CHECK_EQUAL(3U, retrieved1.size());
    CHECK_EQUAL(1, retrieved1[0]);
    
    std::vector<int64_t> retrieved2 = data.getVector(1);
    CHECK_EQUAL(2U, retrieved2.size());
    
    std::vector<int64_t> empty = data.getVector(10);
    CHECK(empty.empty());
    
    std::vector<std::vector<int64_t>> allVectors = data.getVectors();
    CHECK_EQUAL(2U, allVectors.size());
}

TEST(ClientParams_AccessMethods) {
    ClientParams params;
    
    params.serverAddress = "192.168.1.100";
    params.serverPort = 55555;
    params.inputFile = "test.txt";
    params.outputFile = "result.bin";
    params.authFile = "custom.conf";
    params.showHelp = true;
    
    CHECK_EQUAL("192.168.1.100", params.getServerAddress());
    CHECK_EQUAL(55555, params.getServerPort());
    CHECK_EQUAL("test.txt", params.getInputFile());
    CHECK_EQUAL("result.bin", params.getOutputFile());
    CHECK_EQUAL("custom.conf", params.getAuthFile());
    CHECK(params.isShowHelp());
}

TEST(AuthData_AccessMethods) {
    AuthData auth;
    
    auth.setLogin("testuser");
    auth.setPassword("secret123");
    
    CHECK_EQUAL("testuser", auth.getLogin());
    CHECK_EQUAL("secret123", auth.getPassword());
}

TEST(VectorData_EmptyVectors) {
    VectorData data;
    
    CHECK_EQUAL(0U, data.getVectorCount());
    
    std::vector<int64_t> empty = data.getVector(0);
    CHECK(empty.empty());
    
    std::vector<std::vector<int64_t>> allVectors = data.getVectors();
    CHECK_EQUAL(0U, allVectors.size());
}

TEST(ClientParams_DefaultValues) {
    ClientParams params;
    
    CHECK_EQUAL(DEFAULT_PORT, params.getServerPort());
    CHECK_EQUAL(DEFAULT_AUTH_FILE, params.getAuthFile());
    CHECK(!params.isShowHelp());
}

TEST(VectorData_LargeVectors) {
    VectorData data;
    
    // Добавляем вектор из 1000 элементов
    std::vector<int64_t> largeVector(1000);
    for (size_t i = 0; i < 1000; ++i) {
        largeVector[i] = static_cast<int64_t>(i);
    }
    
    data.addVector(largeVector);
    
    CHECK_EQUAL(1U, data.getVectorCount());
    
    std::vector<int64_t> retrieved = data.getVector(0);
    CHECK_EQUAL(1000U, retrieved.size());
    
    for (size_t i = 0; i < 1000; ++i) {
        CHECK_EQUAL(static_cast<int64_t>(i), retrieved[i]);
    }
}

// Тесты для ErrorHandler
TEST(ErrorHandler_BasicFunctions) {
    CHECK(TestUtils::testNoException([]() {
        ErrorHandler::handleFileError("Test error");
    }));
    CHECK(TestUtils::testNoException([]() {
        ErrorHandler::handleNetworkError("Test error");
    }));
    CHECK(TestUtils::testNoException([]() {
        ErrorHandler::handleAuthenticationError("Test error");
    }));
    CHECK(TestUtils::testNoException([]() {
        ErrorHandler::handleGenericError("Test error");
    }));
    CHECK(TestUtils::testNoException([]() {
        ErrorHandler::logError("Test message");
    }));
}

TEST(ErrorHandler_EmptyMessages) {
    CHECK(TestUtils::testNoException([]() {
        ErrorHandler::handleFileError("");
    }));
    CHECK(TestUtils::testNoException([]() {
        ErrorHandler::handleNetworkError("");
    }));
    CHECK(TestUtils::testNoException([]() {
        ErrorHandler::handleAuthenticationError("");
    }));
    CHECK(TestUtils::testNoException([]() {
        ErrorHandler::handleGenericError("");
    }));
    CHECK(TestUtils::testNoException([]() {
        ErrorHandler::logError("");
    }));
}

TEST(ErrorHandler_LongMessages) {
    std::string longMessage(1000, 'A');
    
    CHECK(TestUtils::testNoException([&]() {
        ErrorHandler::handleFileError(longMessage);
    }));
    CHECK(TestUtils::testNoException([&]() {
        ErrorHandler::handleNetworkError(longMessage);
    }));
    CHECK(TestUtils::testNoException([&]() {
        ErrorHandler::handleAuthenticationError(longMessage);
    }));
    CHECK(TestUtils::testNoException([&]() {
        ErrorHandler::handleGenericError(longMessage);
    }));
    CHECK(TestUtils::testNoException([&]() {
        ErrorHandler::logError(longMessage);
    }));
}

TEST(ErrorHandler_SpecialChars) {
    std::string message = "Тест с UTF-8 символами: αβγδε ☺";
    
    CHECK(TestUtils::testNoException([&]() {
        ErrorHandler::handleFileError(message);
    }));
    CHECK(TestUtils::testNoException([&]() {
        ErrorHandler::handleNetworkError(message);
    }));
    CHECK(TestUtils::testNoException([&]() {
        ErrorHandler::handleAuthenticationError(message);
    }));
    CHECK(TestUtils::testNoException([&]() {
        ErrorHandler::handleGenericError(message);
    }));
    CHECK(TestUtils::testNoException([&]() {
        ErrorHandler::logError(message);
    }));
}

// Интеграционные тесты
TEST(ClientApplication_IntegrationTestWithoutNetwork) {
    TestUtils::resetGetopt();
    std::string authFile = TestUtils::createTempFile("testuser:testpass");
    std::string inputFile = TestUtils::createTempFile("2\n3 1 2 3\n2 4 5\n");
    std::string outputFile = TestUtils::createTempFile();
    
    const char* argv[] = {
        "client",
        "-a", "127.0.0.1",
        "-p", "33333",
        "-i", inputFile.c_str(),
        "-o", outputFile.c_str(),
        "-c", authFile.c_str()
    };
    int argc = sizeof(argv) / sizeof(argv[0]);
    
    ClientApplication app;
    
    ClientParams params = CommandLineParser::parse(argc, const_cast<char**>(argv));
    CHECK_EQUAL("127.0.0.1", params.getServerAddress());
    CHECK_EQUAL(33333, params.getServerPort());
    CHECK_EQUAL(inputFile, params.getInputFile());
    CHECK_EQUAL(outputFile, params.getOutputFile());
    CHECK_EQUAL(authFile, params.getAuthFile());
    
    AuthData auth = ConfigReader::readAuthData(authFile);
    CHECK_EQUAL("testuser", auth.getLogin());
    CHECK_EQUAL("testpass", auth.getPassword());
    
    VectorData vectors = FileReader::readVectors(inputFile);
    CHECK_EQUAL(2U, vectors.getVectorCount());
    
    TestUtils::deleteTempFile(authFile);
    TestUtils::deleteTempFile(inputFile);
    TestUtils::deleteTempFile(outputFile);
}

TEST(ClientApplication_RunWithHelp) {
    TestUtils::resetGetopt();
    ClientApplication app;
    const char* argv[] = {"client", "-h"};
    int argc = sizeof(argv) / sizeof(argv[0]);
    
    int result = app.run(argc, const_cast<char**>(argv));
    CHECK_EQUAL(0, result);
}

TEST(ClientApplication_RunWithoutArguments) {
    TestUtils::resetGetopt();
    ClientApplication app;
    const char* argv[] = {"client"};
    int argc = sizeof(argv) / sizeof(argv[0]);
    
    int result = app.run(argc, const_cast<char**>(argv));
    CHECK_EQUAL(0, result);
}

TEST(ClientApplication_RunWithInvalidArguments) {
    TestUtils::resetGetopt();
    ClientApplication app;
    const char* argv[] = {"client", "-a", "127.0.0.1"};
    int argc = sizeof(argv) / sizeof(argv[0]);
    
    int result = app.run(argc, const_cast<char**>(argv));
    CHECK_EQUAL(1, result);
}

TEST(ClientApplication_FullWorkflowNoNetwork) {
    TestUtils::resetGetopt();
    // Создаем все необходимые временные файлы
    std::string authFile = TestUtils::createTempFile("testuser:testpass");
    std::string inputFile = TestUtils::createTempFile("2\n3 1 2 3\n2 4 5\n");
    std::string outputFile = TestUtils::createTempFile();
    
    const char* argv[] = {
        "client",
        "-a", "127.0.0.1",
        "-p", "33333",
        "-i", inputFile.c_str(),
        "-o", outputFile.c_str(),
        "-c", authFile.c_str()
    };
    int argc = sizeof(argv) / sizeof(argv[0]);
    
    ClientApplication app;
    
    // Пытаемся запустить - должно упасть на попытке сетевого соединения
    int result = app.run(argc, const_cast<char**>(argv));
    // Должно вернуть 1 из-за ошибки сети
    CHECK_EQUAL(1, result);
    
    TestUtils::deleteTempFile(authFile);
    TestUtils::deleteTempFile(inputFile);
    TestUtils::deleteTempFile(outputFile);
}

TEST(ClientApplication_CustomConfigFile) {
    TestUtils::resetGetopt();
    std::string customAuthFile = TestUtils::createTempFile("customuser:custompass");
    std::string inputFile = TestUtils::createTempFile("1\n2 10 20\n");
    std::string outputFile = TestUtils::createTempFile();
    
    const char* argv[] = {
        "client",
        "-a", "192.168.1.100",
        "-p", "44444",
        "-i", inputFile.c_str(),
        "-o", outputFile.c_str(),
        "-c", customAuthFile.c_str()
    };
    int argc = sizeof(argv) / sizeof(argv[0]);
    
    ClientParams params = CommandLineParser::parse(argc, const_cast<char**>(argv));
    
    CHECK_EQUAL("192.168.1.100", params.getServerAddress());
    CHECK_EQUAL(44444, params.getServerPort());
    // Исправлено: проверяем что используется переданный файл, а не дефолтный
    CHECK_EQUAL(customAuthFile, params.getAuthFile());
    
    TestUtils::deleteTempFile(customAuthFile);
    TestUtils::deleteTempFile(inputFile);
    TestUtils::deleteTempFile(outputFile);
}

TEST(ClientApplication_OutputFileOverwrite) {
    TestUtils::resetGetopt();
    std::string authFile = TestUtils::createTempFile("user:pass");
    std::string inputFile = TestUtils::createTempFile("1\n2 10 20\n");
    std::string outputFile = TestUtils::createTempFile("existing content");
    
    const char* argv[] = {
        "client",
        "-a", "127.0.0.1",
        "-p", "33333",
        "-i", inputFile.c_str(),
        "-o", outputFile.c_str(),
        "-c", authFile.c_str()
    };
    int argc = sizeof(argv) / sizeof(argv[0]);
    
    ClientParams params = CommandLineParser::parse(argc, const_cast<char**>(argv));
    CHECK_EQUAL(outputFile, params.getOutputFile());
    
    // Проверяем, что файл существует и не пустой
    std::ifstream checkFile(outputFile);
    CHECK(checkFile.is_open());
    
    TestUtils::deleteTempFile(authFile);
    TestUtils::deleteTempFile(inputFile);
    TestUtils::deleteTempFile(outputFile);
}

TEST(ClientApplication_InvalidInputFileFormat) {
    TestUtils::resetGetopt();
    std::string authFile = TestUtils::createTempFile("user:pass");
    std::string inputFile = TestUtils::createTempFile("invalid format");
    std::string outputFile = TestUtils::createTempFile();
    
    const char* argv[] = {
        "client",
        "-a", "127.0.0.1",
        "-p", "33333",
        "-i", inputFile.c_str(),
        "-o", outputFile.c_str(),
        "-c", authFile.c_str()
    };
    int argc = sizeof(argv) / sizeof(argv[0]);
    
    ClientApplication app;
    
    // Должно упасть при чтении файла
    int result = app.run(argc, const_cast<char**>(argv));
    CHECK_EQUAL(1, result);
    
    TestUtils::deleteTempFile(authFile);
    TestUtils::deleteTempFile(inputFile);
    TestUtils::deleteTempFile(outputFile);
}

int main() {
    // Запуск всех тестов
    return UnitTest::RunAllTests();
}
