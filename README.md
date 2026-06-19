# Лазерный интерферометрический дилатометр

Программный симулятор системы мониторинга высокотемпературного дилатометра. Моделирует работу вакуумной камеры, индукционной печи и оптического гетеродинного интерферометра для измерения коэффициента теплового расширения материалов в диапазоне 1300–2000 К.

Физическая модель и методика измерений основаны на научной статье:
[Laser Interferometric Dilatometer Applicable to Temperature Range from 1300 to 2000 K (Watanabe et al., 2001)](https://www.researchgate.net/publication/226307099_Laser_Interferometric_Dilatometer_Applicable_to_Temperature_Range_from_1300_to_2000_K)

## Сборка и запуск

### Зависимости
- C++17 компилятор (GCC 11+)
- GLFW3 (`sudo apt install libglfw3-dev`)
- OpenGL (`sudo apt install libgl1-mesa-dev`)
- DuckDB (`sudo apt install libduckdb-dev`)

### Компиляция
```bash
chmod +x make.sh
./make.sh
