# ООП на примере сокетов

[Отчёт PDF](report.pdf)

[Условие преподавателя](task.pdf)

## Содержание работы

1. Классы и интерфейс
Создан базовый класс TcpSocket. TcpClient и TcpServer наследуются от него закрыто. Клиент открывает нужные методы через using. Сервер принимает соединение и возвращает объект TcpSocket для отправки и получения данных.

2. Управление сокетом
Сокет закрывается в деструкторе. Копирование запрещено, перемещение разрешено. Дескриптор, системные вызовы и различия Windows и Unix скрыты в tcp.cpp. Внешний код работает со строками и std::vector.

3. Обмен данными
Добавлены перегрузки send и receive для std::string и std::vector<uint8_t>. Перед сообщением передаётся длина. Циклы чтения и записи обрабатывают неполную передачу TCP.

4. Проверка
Клиент отправил строку Hello TCP и массив 1, 2, 3, 255. Сервер вернул те же данные. Дополнительно проверена передача 100 000 символов по частям и массива с нулевыми байтами.

СЕРВЕР
Server ready: 55200
Received string: Hello TCP
Received vector: 1 2 3 255 

КЛИЕНТ
Echo: Hello TCP
Vector echoed: 1 2 3 255 

Проверка: обмен выполнен, данные совпадают.


5. Сборка
В CMakeLists.txt библиотека tcp выделена через add_library. Приложение использует её через target_link_libraries. Исходные файлы находятся в папке `code`.


## Запуск

```text
СБОРКА И ЗАПУСК
Откройте папку `code` в Visual Studio Code или Visual Studio 2022.
Нужны компилятор C++17 и CMake.

Сборка из папки `code`:
cmake -S . -B build
cmake --build build --config Release

Сначала в одном терминале:
./build/app server 55101
Затем в другом:
./build/app client 55101

В Windows Visual Studio запускайте build/Release/app.exe.
На Mac или Linux без CMake:
clang++ -std=c++17 -pthread main.cpp tcp.cpp -o app
./app server 55101
В другом терминале: ./app client 55101

Адрес 127.0.0.1: сервер и клиенты работают на одном компьютере.
Сервер завершает работу после одного полного обмена.
Для следующей проверки запустите его снова.
```

## Скриншоты кода и результата

### 1. main.cpp

![1](../_assets/000.jpg)

### 2. main.cpp

![2](../_assets/001.jpg)

### 3. tcp.hpp

![3](../_assets/002.jpg)

### 4. tcp.hpp

![4](../_assets/003.jpg)

### 5. tcp.cpp

![5](../_assets/004.jpg)

### 6. tcp.cpp

![6](../_assets/005.jpg)

### 7. tcp.cpp

![7](../_assets/006.jpg)

### 8. tcp.cpp

![8](../_assets/007.jpg)

### 9. CMakeLists.txt

![9](../_assets/008.jpg)

### 10. Результат.txt

![10](../_assets/009.jpg)

