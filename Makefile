CXX = g++
CXXFLAGS = -std=c++17 -Wall -Wextra -O2
LIBS = -lcryptopp

# Целевой исполняемый файл
TARGET = client

# Исходные файлы
SRCS = client.cpp

# Объектные файлы (создаются из исходных)
OBJS = $(SRCS:.cpp=.o)

# Заголовочные файлы (используются для компиляции исходных файлов)
HEADERS = client.h

# Собрать всё
all: $(TARGET)

# Сборка исполняемого файла: $@ - имя цели (TARGET), $^ - список всех зависимостей (OBJS)
$(TARGET): $(OBJS)
	$(CXX) $(CXXFLAGS) -o $@ $^ $(LIBS)

# Компиляция .cpp в .o:  $@ - имя цели (.o файл), $< - имя первой зависимости (.cpp файл)
%.o: %.cpp $(HEADERS)
	$(CXX) $(CXXFLAGS) -c $< -o $@

# Очистка: удаление объектных файлов и исполняемого файла
clean:
	rm -f $(OBJS) $(TARGET) result.bin

.PHONY: all clean run

