const API = 'http://localhost:8080/api';
let token = '';
let selectedModelId = '';
let printers = [];
let resins = [];

function api(method, path, body) {
    return fetch(API + path, {
        method,
        headers: { 'Content-Type': 'application/json', 'Authorization': 'Bearer ' + token },
        body: body ? JSON.stringify(body) : undefined
    }).then(r => r.json());
}

function uploadFile(path, file) {
    const fd = new FormData(); fd.append('file', file);
    return fetch(API + path, { method: 'POST', headers: { 'Authorization': 'Bearer ' + token }, body: fd }).then(r => r.json());
}

// Auth
function showRegister() {
    document.getElementById('login-form').style.display = 'none';
    document.getElementById('register-form').style.display = 'block';
    document.getElementById('login-error').textContent = '';
}
function showLogin() {
    document.getElementById('register-form').style.display = 'none';
    document.getElementById('login-form').style.display = 'block';
    document.getElementById('login-error').textContent = '';
}
function login() {
    const l = document.getElementById('login-login').value;
    const p = document.getElementById('login-password').value;
    fetch(API + '/auth/login', { method: 'POST', headers: { 'Content-Type': 'application/json' }, body: JSON.stringify({ login: l, password: p }) })
    .then(r => r.json()).then(d => {
        if (d.token) { token = d.token; localStorage.setItem('token', token); showMain(); }
        else document.getElementById('login-error').textContent = d.error || 'Ошибка';
    });
}
function register() {
    const l = document.getElementById('reg-login').value;
    const p = document.getElementById('reg-password').value;
    fetch(API + '/auth/register', { method: 'POST', headers: { 'Content-Type': 'application/json' }, body: JSON.stringify({ login: l, password: p }) })
    .then(r => r.json()).then(d => {
        if (d.user_id) { document.getElementById('login-error').textContent = 'Успешно!'; showLogin(); }
        else document.getElementById('login-error').textContent = d.error || 'Ошибка';
    });
}
function logout() {
    token = ''; selectedModelId = ''; localStorage.removeItem('token');
    document.getElementById('main-screen').style.display = 'none';
    document.getElementById('login-screen').style.display = 'flex';
}

// Main
function showMain() {
    document.getElementById('login-screen').style.display = 'none';
    document.getElementById('main-screen').style.display = 'block';
    loadModels(); loadPrinters(); loadResins(); loadJobs();
    setInterval(loadJobs, 3000);
}

// Printers
function loadPrinters() {
    api('GET', '/printers').then(d => {
        printers = d.printers || [];
        const sel = document.getElementById('printer-select');
        sel.innerHTML = '<option value="">-- выберите --</option>';
        printers.forEach(p => { sel.innerHTML += `<option value="${p.id}">${p.name}</option>`; });
    });
}
function showPrinterModal() { document.getElementById('printer-modal').style.display = 'flex'; }
function closePrinterModal() { document.getElementById('printer-modal').style.display = 'none'; }
function savePrinter() {
    api('POST', '/printers', {
        name: document.getElementById('printer-name').value,
        resolution_x: parseInt(document.getElementById('printer-resx').value),
        resolution_y: parseInt(document.getElementById('printer-resy').value),
        pixel_size_microns: parseInt(document.getElementById('printer-pixel').value)
    }).then(d => { if (d.id) { closePrinterModal(); loadPrinters(); } else alert(d.error || 'Ошибка'); });
}
function onPrinterChange() {
    const id = document.getElementById('printer-select').value;
    const p = printers.find(p => p.id === id);
    document.getElementById('printer-info').textContent = p
        ? `Разрешение: ${p.resolution_x}×${p.resolution_y} · Пиксель: ${p.pixel_size_microns} мкм`
        : '';
}

// Resins
function loadResins() {
    api('GET', '/resins').then(d => {
        resins = d.resins || [];
        const sel = document.getElementById('resin-select');
        sel.innerHTML = '<option value="">-- выберите --</option>';
        resins.forEach(r => { sel.innerHTML += `<option value="${r.id}">${r.name}</option>`; });
    });
}
function showResinModal() { document.getElementById('resin-modal').style.display = 'flex'; }
function closeResinModal() { document.getElementById('resin-modal').style.display = 'none'; }
function saveResin() {
    api('POST', '/resins', {
        name: document.getElementById('resin-name').value,
        exposure_time_ms: parseInt(document.getElementById('resin-exposure').value),
        bottom_exposure_ms: parseInt(document.getElementById('resin-botexp').value),
        bottom_layers: parseInt(document.getElementById('resin-botlayers').value)
    }).then(d => { if (d.id) { closeResinModal(); loadResins(); } else alert(d.error || 'Ошибка'); });
}
function onResinChange() {
    const id = document.getElementById('resin-select').value;
    const r = resins.find(r => r.id === id);
    document.getElementById('resin-info').textContent = r
        ? `Экспозиция: ${(r.exposure_time_ms/1000).toFixed(1)} с · Нижних слоёв: ${r.bottom_layers}`
        : '';
    document.getElementById('exposure-display').value = r ? (r.exposure_time_ms / 1000).toFixed(1) : '2.5';
}

// Models
function uploadModel() {
    const f = document.getElementById('file-input').files[0];
    if (!f) return;
    document.getElementById('upload-status').textContent = 'Загрузка...';
    uploadFile('/models', f).then(d => {
        if (d.model_id) { document.getElementById('upload-status').innerHTML = '<span class="success">Загружено</span>'; loadModels(); }
        else document.getElementById('upload-status').innerHTML = '<span class="error">' + (d.error || 'Ошибка') + '</span>';
    });
}
function loadModels() {
    api('GET', '/models').then(d => {
        const list = document.getElementById('models-list');
        if (!d.models || d.models.length === 0) { list.innerHTML = '<p style="font-size:13px;color:#8b7ab8">Нет моделей</p>'; return; }
        list.innerHTML = d.models.map(m =>
            `<div class="model-item ${m.model_id === selectedModelId ? 'selected' : ''}" onclick="selectModel('${m.model_id}')">
                ${m.name} — ${m.triangle_count} треуг., ${m.dimensions_mm.x.toFixed(1)}×${m.dimensions_mm.y.toFixed(1)}×${m.dimensions_mm.z.toFixed(1)} мм
            </div>`).join('');
    });
}
function selectModel(id) { selectedModelId = id; loadModels(); }

// Jobs
function startSlicing() {
    if (!selectedModelId) { alert('Выберите модель'); return; }
    let params = {
        layer_height_microns: parseInt(document.getElementById('layer-height').value) || 50,
        auto_orientation: true,
        output_resolution_x: 1920, output_resolution_y: 1080, pixel_size_microns: 50,
        exposure_time_ms: 2500, bottom_exposure_ms: 30000, bottom_layers: 6
    };
    const pid = document.getElementById('printer-select').value;
    if (pid) {
        const p = printers.find(p => p.id === pid);
        if (p) { params.output_resolution_x = p.resolution_x; params.output_resolution_y = p.resolution_y; params.pixel_size_microns = p.pixel_size_microns; }
    }
    const rid = document.getElementById('resin-select').value;
    if (rid) {
        const r = resins.find(r => r.id === rid);
        if (r) { params.exposure_time_ms = r.exposure_time_ms; params.bottom_exposure_ms = r.bottom_exposure_ms; params.bottom_layers = r.bottom_layers; }
    }
    document.getElementById('slice-status').textContent = 'Обработка...';
    api('POST', '/jobs', { model_id: selectedModelId, params }).then(d => {
        if (d.job_id) { document.getElementById('slice-status').innerHTML = '<span class="success">Задание создано</span>'; loadJobs(); }
        else document.getElementById('slice-status').innerHTML = '<span class="error">' + (d.error || 'Ошибка') + '</span>';
    });
}
function loadJobs() {
    api('GET', '/jobs').then(d => {
        const list = document.getElementById('jobs-list');
        if (!d.jobs || d.jobs.length === 0) { list.innerHTML = '<p style="font-size:13px;color:#8b7ab8">Нет заданий</p>'; return; }
        list.innerHTML = d.jobs.map(j =>
            `<div class="job-item">
                <span>${j.job_id.slice(0,8)}... — ${j.status}</span>
                <span class="job-status ${j.status}">${j.status}</span>
                ${j.output_ready ? `<button onclick="downloadJob('${j.job_id}')">Скачать</button>` : ''}
            </div>`).join('');
    });
}
function downloadJob(jobId) {
    fetch(API + '/jobs/' + jobId + '/download', { headers: { 'Authorization': 'Bearer ' + token } })
    .then(r => {
        const disp = r.headers.get('Content-Disposition');
        let fn = 'model.sl1';
        if (disp) { const m = disp.match(/filename="?(.+?)"?$/); if (m) fn = m[1]; }
        return r.blob().then(b => ({ blob: b, filename: fn }));
    })
    .then(({ blob, filename }) => {
        const url = URL.createObjectURL(blob); const a = document.createElement('a');
        a.href = url; a.download = filename; a.click(); URL.revokeObjectURL(url);
    });
}

// Start
const st = localStorage.getItem('token');
if (st) { token = st; showMain(); }