# Proxy++

Лёгковесный HTTP-сервер на C++17 с поддержкой проксирования, кэширования и административного интерфейса.

## Возможности

* HTTP-прокси сервер
* Кэширование HTTP-ответов
* Фильтрация URL и доменов
* Панель администратора
* Управление разрешёнными ресурсами
* Контейнеризация через Docker
* Автоматизированное тестирование

## Требования

* macOS 10.14+
* CMake 3.16+
* Компилятор с поддержкой C++17
* Homebrew

## Сборка

```bash
git clone <repository>
cd Proxy++

mkdir -p build
cd build

cmake ..
make -j$(sysctl -n hw.ncpu)
```

## Настройка администратора

Перед первым запуском необходимо создать конфигурацию с хешем пароля администратора.

Сгенерируйте SHA-256 хеш:

```bash
echo -n "your_password" | openssl dgst -sha256 -hex
```

Создайте файл `config/admin.json`:

```json
{
  "admin": {
    "password_hash": "YOUR_SHA256_HASH"
  }
}
```

Пример для пароля `admin`:

```json
{
  "admin": {
    "password_hash": "8c6976e5b5410415bde908bd4dee15dfb167a9c873fc4bb8a81f6f2ab448a918"
  }
}
```

## Запуск

Из директории `build`:

```bash
./proxy++
```

По умолчанию сервер запускается на порту `8080`.

## Тестирование

### Unit-тесты

```bash
./tests/proxy_unit_tests
```

### Сценарные тесты

```bash
./tests/proxy_scenario_admin_login
./tests/proxy_scenario_cache_cleanup
./tests/proxy_scenario_http_cache
./tests/proxy_scenario_blocked_url
./tests/proxy_scenario_http_success
./tests/proxy_scenario_url_filter
```

## Docker

Сборка образа:

```bash
docker build -t proxypp:latest .
```

Запуск сервера:

```bash
docker run --rm -p 8080:8080 proxypp:latest
```

Запуск с пользовательскими параметрами:

```bash
docker run --rm -p 9090:9090 proxypp:latest --host 0.0.0.0 --port 9090
```

Запуск тестов внутри контейнера:

```bash
# Unit-тесты
docker run --rm \
  --entrypoint /opt/proxypp/bin/proxy_unit_tests \
  proxypp:latest

# Сценарный тест
docker run --rm \
  --entrypoint /opt/proxypp/bin/proxy_scenario_admin_login \
  proxypp:latest
```
