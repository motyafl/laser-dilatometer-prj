#include <iostream>
#include <vector>
#include <string>
#include "duckdb.hpp" // Файл должен быть в той же папке
#include "protocol.hpp"

using namespace duckdb;

int main() {
    try {
        // 1. Подключение к базе (файл создастся в текущей папке)
        DuckDB db("test.duckdb");
        Connection con(db);

        // 2. Создаем таблицу базовым SQL-запросом
        // con.Query("CREATE TABLE IF NOT EXISTS users (id INTEGER, name VARCHAR, score DOUBLE)");
        con.Query("CREATE TABLE IF NOT EXISTS params (r_T DOUBLE, pressure DOUBLE, temp DOUBLE)");

        // 3. Динамическая запись через Appender (Базовые методы)
        {
            // Appender appender(con, "users");
            Appender appender(con, "Telemetry");

            // Тестовые данные
            struct User { int id; std::string name; double score; };
            std::vector<User> new_users = {
                {1, "Alice", 95.5},
                {2, "Bob", 88.0},
                {3, "Charlie", 72.3}
            };

//            for (const auto& user : new_users) {
	while(true) {
                // Обязательно начинаем строку
                appender.BeginRow();

                // Используем базовый метод Append<T> для каждого типа данных
                //appender.Append<int32_t>(user.id);
                // Для строк DuckDB требует преобразования в свой тип string_t
                //appender.Append<string_t>(string_t(user.name));
                appender.Append<double>(Telemetry.real_time);
                appender.Append<double>(Telemetry.temperature);
                appender.Append<double>(Telemetry.pressure);

                // Обязательно завершаем строку
                appender.EndRow();
            }
            // Данные записываются на диск при выходе из блока (деструктор appender)
        }

        // 4. Чтение данных (Базовый SELECT)
	//auto result = con.Query("SELECT id, name, score FROM users");
        auto result = con.Query("SELECT r_T, pressure, temp FROM params");

        if (result->HasError()) {
            std::cerr << "Ошибка SQL: " << result->GetError() << std::endl;
            return 1;
        }

        // 5. Вывод данных на экран
        std::cout << "Содержимое таблицы users:" << std::endl;
        for (auto& row : *result) {
            // Используем GetValue<T> для получения данных из колонок
            int32_t id = row.GetValue<int32_t>(0);
            std::string name = row.GetValue<std::string>(1);
            double score = row.GetValue<double>(2);

            std::cout << "ID: " << id << " | Name: " << name << " | Score: " << score << std::endl;
        }

    } catch (const std::exception& ex) {
        std::cerr << "Ошибка: " << ex.what() << std::endl;
        return 1;
    }

    return 0;
}
