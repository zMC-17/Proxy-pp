/**
 * @file app.js
 * @brief Admin Panel JavaScript логика
 */

// =============== Конфигурация ===============

const API_BASE_URL = 'http://localhost:8080';
const STORAGE_KEY_TOKEN = 'proxypp_token';
const STORAGE_KEY_USER = 'proxypp_user';

// =============== Утилиты ===============

/**
 * Показать модальное окно с сообщением
 */
function showModal(title, message) {
    const modal = document.getElementById('modal');
    document.getElementById('modalTitle').textContent = title;
    document.getElementById('modalMessage').textContent = message;
    modal.style.display = 'flex';

    const closeBtn = () => {
        modal.style.display = 'none';
    };

    document.getElementById('modalClose').onclick = closeBtn;
    document.getElementById('modalOkBtn').onclick = closeBtn;
    modal.onclick = (e) => {
        if (e.target === modal) closeBtn();
    };
}

/**
 * Показать ошибку в элементе
 */
function showError(elementId, message) {
    const element = document.getElementById(elementId);
    if (element) {
        element.textContent = message;
        element.style.display = 'block';
    }
}

/**
 * Скрыть ошибку
 */
function hideError(elementId) {
    const element = document.getElementById(elementId);
    if (element) {
        element.style.display = 'none';
    }
}

/**
 * Показать успех
 */
function showSuccess(elementId, message) {
    const element = document.getElementById(elementId);
    if (element) {
        element.textContent = message;
        element.style.display = 'block';
        setTimeout(() => {
            element.style.display = 'none';
        }, 3000);
    }
}

/**
 * Получить токен из localStorage
 */
function getToken() {
    return localStorage.getItem(STORAGE_KEY_TOKEN);
}

/**
 * Установить токен в localStorage
 */
function setToken(token) {
    localStorage.setItem(STORAGE_KEY_TOKEN, token);
}

/**
 * Удалить токен
 */
function removeToken() {
    localStorage.removeItem(STORAGE_KEY_TOKEN);
    localStorage.removeItem(STORAGE_KEY_USER);
}

/**
 * Проверить наличие токена
 */
function hasToken() {
    return getToken() !== null;
}

/**
 * Сделать API запрос с аутентификацией
 */
async function apiCall(endpoint, options = {}) {
    const url = `${API_BASE_URL}${endpoint}`;
    const headers = {
        'Content-Type': 'application/json',
        ...options.headers
    };

    // Добавить токен если он есть
    const token = getToken();
    if (token && !endpoint.includes('login')) {
        headers['Authorization'] = `Bearer ${token}`;
        console.log('Добавлен Bearer token в заголовок');
    }

    try {
        console.log(`API Request: ${options.method || 'GET'} ${url}`);

        const response = await fetch(url, {
            ...options,
            headers
        });

        console.log(`API Response status: ${response.status}`);

        // Пытаемся прочитать JSON ответ в любом случае
        let data = null;
        try {
            const text = await response.clone().text();
            if (text) {
                data = JSON.parse(text);
            }
        } catch (e) {
            console.warn('Не удалось распарсить ответ как JSON', e);
        }

        if (!response.ok) {
            if (response.status === 401 && !endpoint.includes('login')) {
                // Токен истек ТОЛЬКО для защищенных endpoint'ов
                console.warn('401 для защищённого endpoint, выход');
                removeToken();
                window.location.href = '/login';
                return null;
            }

            // Возвращаем ошибку с сообщением от сервера или default
            const errorMsg = (data && data.message) ? data.message : `HTTP ${response.status}`;
            throw new Error(errorMsg);
        }

        return data;
    } catch (error) {
        console.error(`API Error: ${endpoint}`, error);
        throw error;
    }
}

/**
 * Форматировать дату и время
 */
function formatDateTime(timestamp) {
    const date = new Date(timestamp);
    return date.toLocaleString('ru-RU');
}

/**
 * Форматировать логи уровень
 */
function formatLogLevel(level) {
    const icons = {
        'INFO': 'ℹ️',
        'WARNING': '⚠️',
        'ERROR': '❌'
    };
    return (icons[level] || '•') + ' ' + level;
}

/**
 * Переводить TTL в более читаемый формат
 */
function formatTTL(seconds) {
    if (seconds < 60) return `${seconds} сек`;
    if (seconds < 3600) return `${Math.floor(seconds / 60)} мин`;
    return `${Math.floor(seconds / 3600)} часов`;
}

/**
 * Конвертировать TTL в минуты
 */
function ttlToMinutes(seconds) {
    return Math.floor(seconds / 60);
}

// =============== Логин страница ===============

/**
 * Инициализация логин страницы
 */
function handleLoginPageInit() {
    // Если уже авторизирован, редирект на приложение
    if (hasToken()) {
        window.location.href = '/';
        return;
    }

    const loginForm = document.getElementById('loginForm');
    const errorMessage = document.getElementById('errorMessage');
    const passwordInput = document.getElementById('password');

    // Очистить ошибку при вводе
    passwordInput.addEventListener('input', () => {
        errorMessage.style.display = 'none';
    });

    // Обработчик формы логина
    loginForm.addEventListener('submit', async (e) => {
        e.preventDefault();

        const password = passwordInput.value;
        const loginBtn = loginForm.querySelector('button');
        const originalText = loginBtn.textContent;

        try {
            loginBtn.disabled = true;
            loginBtn.textContent = 'Загружаем...';
            errorMessage.style.display = 'none';

            console.log('Отправляем пароль на сервер:', { password });

            const data = await apiCall('/api/login', {
                method: 'POST',
                body: JSON.stringify({ password })
            });

            console.log('Ответ сервера:', data);

            if (data && data.token) {
                setToken(data.token);
                console.log('Токен сохранен:', data.token);
                // Редирект на приложение
                window.location.href = '/';
            } else if (data && data.message) {
                throw new Error(data.message || 'Неверный ответ сервера');
            } else {
                throw new Error('Неверный ответ сервера');
            }
        } catch (error) {
            console.error('Ошибка входа:', error);
            const errorMsg = error.message || 'Ошибка входа. Проверьте пароль.';
            showError('errorMessage', '❌ ' + errorMsg);
            passwordInput.value = '';
            passwordInput.focus();
        } finally {
            loginBtn.disabled = false;
            loginBtn.textContent = originalText;
        }
    });
}

// =============== Основное приложение ===============

/**
 * Инициализация главного приложения
 */
function handleAppInit() {
    // Если не авторизирован, редирект на логин
    if (!hasToken()) {
        window.location.href = '/login';
        return;
    }

    // Установить обработчики навигации
    setupNavigation();

    // Установить обработчики выхода
    setupLogout();

    // Загрузить начальные данные
    loadDashboard();

    // Установить обработчики форм
    setupFormHandlers();

    // Установить интервал обновления
    setInterval(loadDashboard, 30000); // Каждые 30 сек
}

/**
 * Установить обработчики навигации
 */
function setupNavigation() {
    const navLinks = document.querySelectorAll('.nav-link');

    navLinks.forEach(link => {
        link.addEventListener('click', (e) => {
            e.preventDefault();
            const section = link.getAttribute('data-section');

            // Обновить активный класс
            navLinks.forEach(l => l.classList.remove('active'));
            link.classList.add('active');

            // Показать страницу
            showPage(section);

            // Обновить заголовок
            updatePageTitle(section);
        });
    });
}

/**
 * Показать страницу
 */
function showPage(section) {
    const pages = document.querySelectorAll('.page');
    pages.forEach(page => page.classList.remove('active'));

    const pageId = `${section}-page`;
    const page = document.getElementById(pageId);
    if (page) {
        page.classList.add('active');

        // Загрузить данные для страницы
        if (section === 'whitelist') {
            loadWhitelist();
        } else if (section === 'logs') {
            loadLogs();
        } else if (section === 'cache') {
            loadCacheSettings();
        }
    }
}

/**
 * Обновить заголовок страницы
 */
function updatePageTitle(section) {
    const titles = {
        'dashboard': { title: 'Панель управления', subtitle: 'Управление прокси-сервером' },
        'whitelist': { title: 'Whitelist доменов', subtitle: 'Управление разрешенными доменами' },
        'cache': { title: 'Управление кешем', subtitle: 'Очистка и настройка кеша' },
        'logs': { title: 'Логи', subtitle: 'Просмотр журнала операций' },
        'settings': { title: 'Настройки', subtitle: 'Конфигурация сервера' }
    };

    const page = titles[section];
    if (page) {
        document.getElementById('pageTitle').textContent = page.title;
        document.getElementById('pageSubtitle').textContent = page.subtitle;
    }
}

/**
 * Установить обработчик выхода
 */
function setupLogout() {
    document.getElementById('logoutBtn').addEventListener('click', () => {
        removeToken();
        window.location.href = '/login';
    });
}

/**
 * Установить обработчики форм
 */
function setupFormHandlers() {
    // Добавить домен
    const addDomainForm = document.getElementById('addDomainForm');
    addDomainForm.addEventListener('submit', async (e) => {
        e.preventDefault();
        const domain = document.getElementById('newDomain').value.trim();

        if (!domain) {
            showError('domainError', 'Введите домен');
            return;
        }

        try {
            await apiCall('/api/whitelist/add', {
                method: 'POST',
                body: JSON.stringify({ domain })
            });

            document.getElementById('newDomain').value = '';
            hideError('domainError');
            loadWhitelist();
            loadDashboard();
            showModal('✅ Успешно', `Домен "${domain}" добавлен в whitelist`);
        } catch (error) {
            showError('domainError', 'Ошибка при добавлении домена');
        }
    });

    // Удалить URL из кеша
    const removeCacheForm = document.getElementById('removeCacheForm');
    removeCacheForm.addEventListener('submit', async (e) => {
        e.preventDefault();
        const url = document.getElementById('cacheUrl').value.trim();

        try {
            await apiCall('/api/cache/remove', {
                method: 'POST',
                body: JSON.stringify({ url })
            });

            document.getElementById('cacheUrl').value = '';
            hideError('cacheError');
            showModal('✅ Успешно', `URL удален из кеша`);
            // Перезагрузить информацию о кеше
            loadCacheSettings();
        } catch (error) {
            showError('cacheError', 'Ошибка при удалении URL');
        }
    });

    // Изменить TTL
    const ttlForm = document.getElementById('ttlForm');
    ttlForm.addEventListener('submit', async (e) => {
        e.preventDefault();
        const ttl_seconds = parseInt(document.getElementById('ttlInput').value);

        try {
            await apiCall('/api/settings/cache', {
                method: 'POST',
                body: JSON.stringify({ ttl_seconds })
            });

            hideError('ttlError');
            updateTTLDisplay(ttl_seconds);
            showModal('✅ Успешно', `TTL установлен: ${formatTTL(ttl_seconds)}`);
        } catch (error) {
            showError('ttlError', 'Ошибка при изменении TTL');
        }
    });

    // Очистить кеш
    document.getElementById('cacheClearBtn').addEventListener('click', async () => {
        if (!confirm('Вы уверены что хотите очистить весь кеш?')) {
            return;
        }

        try {
            await apiCall('/api/cache/clear', {
                method: 'POST'
            });

            showModal('✅ Успешно', 'Кеш очищен');
            // Перезагрузить информацию о кеше
            loadCacheSettings();
        } catch (error) {
            showModal('❌ Ошибка', 'Не удалось очистить кеш');
        }
    });

    // Быстрые действия
    document.getElementById('quickCacheClear').addEventListener('click', async () => {
        if (!confirm('Очистить кеш?')) return;
        try {
            await apiCall('/api/cache/clear', { method: 'POST' });
            showModal('✅ Успешно', 'Кеш очищен');
            loadCacheSettings();
        } catch (error) {
            showModal('❌ Ошибка', 'Ошибка при очистке кеша');
        }
    });

    document.getElementById('quickRefreshLogs').addEventListener('click', () => {
        loadLogs();
        showModal('🔄', 'Логи обновлены');
    });

    document.getElementById('quickShowWhitelist').addEventListener('click', () => {
        document.querySelector('[data-section="whitelist"]').click();
    });

    // Обновить логи
    document.getElementById('refreshLogsBtn').addEventListener('click', loadLogs);

    // Скачать логи
    document.getElementById('downloadLogsBtn').addEventListener('click', downloadLogs);

    // Количество логов
    document.getElementById('logCount').addEventListener('change', loadLogs);
}

/**
 * Загрузить панель управления
 */
async function loadDashboard() {
    try {
        // Загрузить список доменов
        const whitelistData = await apiCall('/api/whitelist');
        if (whitelistData) {
            const count = whitelistData.domains ? whitelistData.domains.length : 0;
            document.getElementById('domainCount').textContent = count;
        }

        // Загрузить последние логи
        const logsData = await apiCall('/api/logs?count=5');
        if (logsData && logsData.logs) {
            displayRecentLogs(logsData.logs);
        }
    } catch (error) {
        console.error('Error loading dashboard:', error);
    }
}

/**
 * Показать последние логи
 */
function displayRecentLogs(logs) {
    const container = document.getElementById('recentLogs');

    if (logs.length === 0) {
        container.innerHTML = '<p class="text-muted">Логи отсутствуют</p>';
        return;
    }

    container.innerHTML = logs.map(log => `
        <div class="log-item log-level-${log.level}">
            <div class="log-timestamp">🕐 ${log.timestamp}</div>
            <div>
                <span class="log-level-badge">${formatLogLevel(log.level)}</span>
                <span class="log-message">${log.message}</span>
            </div>
        </div>
    `).join('');
}

/**
 * Загрузить whitelist
 */
async function loadWhitelist() {
    const container = document.getElementById('whitelistContainer');
    container.innerHTML = '<p class="text-muted">Загружаем...</p>';

    try {
        const data = await apiCall('/api/whitelist');
        const domains = data && data.domains ? data.domains : [];

        if (domains.length === 0) {
            container.innerHTML = '<p class="text-muted">Whitelist пуст</p>';
            return;
        }

        container.innerHTML = domains.map(domain => `
            <div class="domain-item">
                <span class="domain-name">🔗 ${domain}</span>
                <button class="domain-remove" onclick="removeDomain('${domain}')">
                    ✕ Удалить
                </button>
            </div>
        `).join('');
    } catch (error) {
        container.innerHTML = '<p class="text-muted">Ошибка при загрузке whitelist</p>';
    }
}

/**
 * Удалить домен из whitelist
 */
async function removeDomain(domain) {
    if (!confirm(`Удалить домен "${domain}" из whitelist?`)) {
        return;
    }

    try {
        await apiCall('/api/whitelist/remove', {
            method: 'POST',
            body: JSON.stringify({ domain })
        });

        loadWhitelist();
        loadDashboard();
        showModal('✅ Успешно', `Домен "${domain}" удален`);
    } catch (error) {
        showModal('❌ Ошибка', 'Не удалось удалить домен');
    }
}

/**
 * Загрузить логи
 */
async function loadLogs() {
    const container = document.getElementById('logsContainer');
    const count = document.getElementById('logCount').value;

    container.innerHTML = '<p class="text-muted">Загружаем логи...</p>';

    try {
        const data = await apiCall(`/api/logs?count=${count}`);
        const logs = data && data.logs ? data.logs : [];

        if (logs.length === 0) {
            container.innerHTML = '<p class="text-muted">Логи отсутствуют</p>';
            return;
        }

        container.innerHTML = logs.map(log => `
            <div class="log-item log-level-${log.level}">
                <div class="log-timestamp">🕐 ${log.timestamp}</div>
                <div>
                    <span class="log-level-badge">${formatLogLevel(log.level)}</span>
                    <span class="log-message">${log.message}</span>
                </div>
            </div>
        `).join('');
    } catch (error) {
        container.innerHTML = '<p class="text-muted">Ошибка при загрузке логов</p>';
    }
}

/**
 * Скачать логи как JSON
 */
async function downloadLogs() {
    try {
        const data = await apiCall('/api/logs?count=1000');
        const logs = data && data.logs ? data.logs : [];

        const json = JSON.stringify(logs, null, 2);
        const blob = new Blob([json], { type: 'application/json' });
        const url = window.URL.createObjectURL(blob);
        const a = document.createElement('a');
        a.href = url;
        a.download = `proxy_logs_${new Date().toISOString()}.json`;
        a.click();
        window.URL.revokeObjectURL(url);

        showModal('✅ Успешно', 'Логи скачаны');
    } catch (error) {
        showModal('❌ Ошибка', 'Не удалось скачать логи');
    }
}

/**
 * Загрузить настройки кеша
 */
async function loadCacheSettings() {
    try {
        // Получить информацию о кеше от нового endpoint
        const cacheData = await apiCall('/api/cache');
        console.log('Cache data received:', cacheData);

        // Обновить информацию о TTL
        if (cacheData.ttl_seconds) {
            updateTTLDisplay(cacheData.ttl_seconds);
        }

        // Обновить информацию о размере кеша
        if (document.getElementById('cacheStats')) {
            updateCacheStats(cacheData);
        }
    } catch (error) {
        console.error('Error loading cache settings:', error);
    }
}

/**
 * Обновить статистику кеша
 */
function updateCacheStats(cacheData) {
    const stats = document.getElementById('cacheStats');
    if (!stats) return;

    const html = `
        <div class="cache-stats-container">
            <div class="stat-item">
                <span class="stat-label">Размер кеша:</span>
                <span class="stat-value">${cacheData.cache_size || 0} записей</span>
            </div>
            <div class="stat-item">
                <span class="stat-label">TTL:</span>
                <span class="stat-value">${cacheData.ttl_seconds ? (cacheData.ttl_seconds / 60).toFixed(0) : 0} минут</span>
            </div>
        </div>
    `;
    stats.innerHTML = html;

    // Обновить список кешированных URL если присутствует
    const cacheList = document.getElementById('cachedUrlsList');
    if (cacheList && cacheData.cached_urls && Array.isArray(cacheData.cached_urls)) {
        if (cacheData.cached_urls.length === 0) {
            cacheList.innerHTML = '<p class="empty-message">Кеш пуст</p>';
        } else {
            const items = cacheData.cached_urls.map(url => `
                <div class="cache-item">
                    <span class="cache-url">${url}</span>
                    <button class="btn btn-sm" onclick="removeCacheItem('${url.replace(/'/g, "\\'")}')">Удалить</button>
                </div>
            `).join('');
            cacheList.innerHTML = items;
        }
    }
}

/**
 * Обновить отображение TTL
 */
function updateTTLDisplay(ttl_seconds) {
    document.getElementById('currentTTL').textContent = ttl_seconds;
    document.getElementById('currentTTLMinutes').textContent = ttlToMinutes(ttl_seconds);
    document.getElementById('settingsTTL').value = ttl_seconds;
}

/**
 * Удалить конкретный URL из кеша
 */
async function removeCacheItem(url) {
    if (!confirm(`Удалить из кеша: ${url}?`)) {
        return;
    }

    try {
        await apiCall('/api/cache/remove', {
            method: 'POST',
            headers: {
                'Content-Type': 'application/json'
            },
            body: JSON.stringify({ url: url })
        });

        showModal('✅ Успешно', `URL удален из кеша`);
        // Перезагрузить информацию о кеше
        loadCacheSettings();
    } catch (error) {
        showModal('❌ Ошибка', 'Не удалось удалить URL из кеша');
        console.error('Error removing from cache:', error);
    }
}
