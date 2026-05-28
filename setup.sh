#!/bin/bash

# ====================================================================
# setup.sh - Скрипт для быстрой настройки проекта Proxy++
#
# Использование: bash setup.sh
# ====================================================================

set -e  # Выход при первой ошибке

echo "╔════════════════════════════════════════════════════════════╗"
echo "║         Proxy++ - Настройка проекта на macOS               ║"
echo "╚════════════════════════════════════════════════════════════╝"
echo ""

# ====================================================================
# Проверка зависимостей
# ====================================================================

echo "📋 Проверка зависимостей системы..."

# Проверка Homebrew
if ! command -v brew &> /dev/null; then
    echo ""
    echo "❌ Homebrew не установлен!"
    echo "   Установите Homebrew с https://brew.sh"
    echo "   Или выполните:"
    echo "   /bin/bash -c \"\$(curl -fsSL https://raw.githubusercontent.com/Homebrew/install/HEAD/install.sh)\""
    exit 1
fi

# Проверка CMake
if ! command -v cmake &> /dev/null; then
    echo ""
    echo "⚠️  CMake не установлен. Устанавливаю..."
    brew install cmake
fi

# Проверка компилятора
if ! command -v clang++ &> /dev/null; then
    echo ""
    echo "❌ Компилятор Clang не найден!"
    echo "   Пожалуйста, установите Command Line Tools:"
    echo "   xcode-select --install"
    exit 1
fi

echo "✅ Зависимости системы в порядке"
echo ""

# ====================================================================
# Установка C++ библиотек
# ====================================================================

echo "📦 Установка C++ библиотек через Homebrew..."
echo ""

echo "   → Установка cpp-httplib..."
if brew list cpp-httplib &>/dev/null; then
    echo "     ✓ cpp-httplib уже установлен"
else
    brew install cpp-httplib
    echo "     ✓ cpp-httplib установлен"
fi

echo "   → Установка nlohmann-json..."
if brew list nlohmann-json &>/dev/null; then
    echo "     ✓ nlohmann-json уже установлен"
else
    brew install nlohmann-json
    echo "     ✓ nlohmann-json установлен"
fi

echo ""
echo "✅ Все библиотеки установлены"
echo ""

# ====================================================================
# Создание структуры директорий
# ====================================================================

echo "📁 Создание структуры директорий..."

mkdir -p include
mkdir -p src/{admin,auth,cache,filter,handlers,logging,models,server}
mkdir -p tests
mkdir -p external
mkdir -p build

echo "✅ Структура директорий создана"
echo ""

# ====================================================================
# Сборка проекта
# ====================================================================

echo "🔨 Компиляция проекта..."
echo ""

cd build
cmake ..
make -j$(sysctl -n hw.ncpu)

echo ""
echo "✅ Проект успешно собран!"
echo ""

# ====================================================================
# Итоговая информация
# ====================================================================

EXECUTABLE="$(pwd)/proxy++"

echo "╔════════════════════════════════════════════════════════════╗"
echo "║                  ✅ ГОТОВО!                                ║"
echo "╚════════════════════════════════════════════════════════════╝"
echo ""
echo "📍 Исполняемый файл: $EXECUTABLE"
echo ""
echo "🚀 Для запуска сервера выполните:"
echo ""
echo "   cd $(pwd)/.."
echo "   make run"
echo ""
echo "   или"
echo ""
echo "   $EXECUTABLE"
echo ""
echo "🧪 Для тестирования в отдельном терминале:"
echo ""
echo "   curl http://localhost:8080/health | jq"
echo ""
echo "📚 Документация: README.md"
echo "🛠️  Команды сборки: make help"
echo ""
