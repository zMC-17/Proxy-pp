# Proxy++ - C++17 HTTP Сервер

Минимальный проект на C++17 с использованием CMake для создания HTTP сервера на macOS.

## 📋 Требования

- macOS 10.14+
- CMake 3.16+
- Компилятор с поддержкой C++17 (Clang, GCC)
- Homebrew (для установки зависимостей)


## 📁 Структура проекта

Proxy++/
├── CMakeLists.txt          # Конфигурация сборки
├── include/                # Заголовочные файлы проекта
│   └── (для будущих компонентов)
├── src/
│   ├── main.cpp            # Точка входа
│   ├── auth/               # Модуль аутентификации (будущее)
│   ├── cache/              # Модуль кэширования
│   ├── filter/             # Фильтры запросов
│   ├── handlers/           # Обработчики маршрутов
│   ├── logging/            # Логирование
│   ├── models/             # Модели данных
│   ├── server/             # Основная логика сервера
│   └── admin/              # Админ панель/API
├── external/               # Внешние зависимости (Git submodules)
│   ├── cpp-httplib/        # HTTP библиотека
│   └── nlohmann_json/      # JSON библиотека
├── tests/                  # Тесты
├── frontend/               # Web интерфейс (опционально)
└── README.md               # Этот файл

## 🏗️ Сборка проекта

### На macOS:

```bash
# Перейти в директорию проекта
cd /Users/german_sd/Documents/Учёба/Программирование/ПКС/Proxy++

# Создать директорию для сборки
mkdir -p build
cd build

# Запустить CMake
cmake ..

# Собрать проект
make

# Или более быстро (параллельная сборка)
make -j$(sysctl -n hw.ncpu)
```

## 🚀 Запуск сервера

### Шаг 1: Конфигурация пароля администратора

Перед первым запуском сервер требует конфигурации пароля администратора.

**Первый запуск без конфига:**

```bash
cd build
./proxy++
```

Вы увидите сообщение об ошибке с инструкциями. Это нормально - нужно один раз создать конфиг.

**Создание конфига:**

1. Сгенерируйте SHA-256 хеш вашего пароля:
```bash
echo -n "yourpassword" | openssl dgst -sha256 -hex
```

Результат будет выглядеть как: `abc123def456...` (64 символа).

2. Создайте файл конфигурации `config/admin.json`:
```json
{
  "admin": {
    "password_hash": "ВСТАВЬТЕ_ХЕШ_СЮДА"
  }
}
```

**Пример для пароля "admin":**
```bash
# Генерируем хеш
echo -n "admin" | openssl dgst -sha256 -hex
# Результат: 8c6976e5b5410415bde908bd4dee15dfb167a9c873fc4bb8a81f6f2ab448a918

# Создаем конфиг
cat > ../config/admin.json << 'EOF'
{
  "admin": {
    "password_hash": "8c6976e5b5410415bde908bd4dee15dfb167a9c873fc4bb8a81f6f2ab448a918"
  }
}
EOF
```

После создания конфига можно запустить сервер.

### Шаг 2: Запуск сервера

После успешной конфигурации:

```bash
# Из директории build
./proxy++



## 🧪 Запуск тестов

### 📋 Типы тестов

**1. Unit тесты** - проверяют отдельные компоненты:

./tests/proxy_unit_tests

**2. Сценарии** - проверяют реальные сценарии использования:

```bash
# Сценарий: вход администратора и управление доменами
./tests/proxy_scenario_admin_login

# Сценарий: очистка кэша
./tests/proxy_scenario_cache_cleanup

# Сценарий: HTTP прокси с кэшированием
./tests/proxy_scenario_http_cache

# Сценарий: блокировка неразрешенных доменов
./tests/proxy_scenario_blocked_url

# Сценарий: успешный HTTP запрос
./tests/proxy_scenario_http_success

# Сценарий: фильтрация URL
./tests/proxy_scenario_url_filter
```




## 🐳 Docker

*Сборка образа и запуск сервера:*

docker build -t proxypp:latest .
docker run --rm -p 8080:8080 proxypp:latest


*Аргументы командной строки передаются приложению напрямую:*

docker run --rm -p 9090:9090 proxypp:latest --host 0.0.0.0 --port 9090


*Тесты можно вызвать вручную можно вызвать вручную внутри контейнера:*

Юнит-тесты:
docker run --rm --entrypoint /opt/proxypp/bin/proxy_unit_tests proxypp:latest

Сценарий (пример):
docker run --rm --entrypoint /opt/proxypp/bin/proxy_scenario_admin_login proxypp:latest
