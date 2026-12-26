#pragma once

const char WEB_STYLE[] = R"rawliteral(
<style>
  :root {
    color-scheme: dark;
    font-family: Inter, ui-sans-serif, system-ui, -apple-system, BlinkMacSystemFont, "Segoe UI", sans-serif;
    color: #e5edf7;
    background: #0b1220;
  }
  * { box-sizing: border-box; }
  body { margin: 0; min-height: 100vh; background: #0b1220; color: #e5edf7; }
  a { color: inherit; }
  .topbar { background: #101b2d; border-bottom: 1px solid #243247; }
  .topbar-inner { max-width: 1080px; margin: 0 auto; min-height: 68px; padding: 12px 22px; display: flex; align-items: center; justify-content: space-between; gap: 18px; }
  .brand { color: #f8fafc; text-decoration: none; font-size: 17px; font-weight: 750; letter-spacing: .02em; white-space: nowrap; }
  .nav { display: flex; flex-wrap: wrap; gap: 8px; }
  .nav a { color: #a9b8cc; text-decoration: none; font-size: 14px; padding: 9px 12px; border-radius: 9px; }
  .nav a:hover, .nav a:focus { color: #fff; background: #22324a; }
  .container { width: min(100% - 32px, 1000px); margin: 0 auto; padding: 34px 0 48px; }
  .page-heading { margin: 0 0 24px; }
  .eyebrow { color: #38bdf8; font-size: 12px; font-weight: 700; letter-spacing: .12em; text-transform: uppercase; margin: 0 0 8px; }
  h1 { font-size: clamp(25px, 5vw, 34px); letter-spacing: -.03em; margin: 0 0 8px; color: #f8fafc; }
  h2 { font-size: 18px; margin: 0 0 16px; color: #f8fafc; }
  .subtitle, .muted { color: #91a2b8; line-height: 1.55; margin: 0; }
  .grid { display: grid; grid-template-columns: repeat(auto-fit, minmax(190px, 1fr)); gap: 14px; }
  .card { background: #142136; border: 1px solid #26364d; border-radius: 15px; padding: 18px; }
  .metric-label { color: #9aabc0; font-size: 13px; margin-bottom: 10px; }
  .metric-value { color: #f8fafc; font-size: clamp(23px, 4vw, 30px); font-weight: 700; line-height: 1.2; overflow-wrap: anywhere; }
  .metric-unit { color: #91a2b8; font-size: 13px; font-weight: 500; }
  .section { margin-top: 22px; }
  .form-grid { display: grid; grid-template-columns: repeat(auto-fit, minmax(180px, 1fr)); gap: 14px; }
  label { color: #b8c5d6; font-size: 13px; display: grid; gap: 7px; }
  input { width: 100%; border: 1px solid #34465f; border-radius: 9px; background: #0c1728; color: #f8fafc; padding: 11px 12px; font: inherit; }
  input:focus { outline: 2px solid #38bdf8; outline-offset: 1px; }
  .actions { display: flex; flex-wrap: wrap; gap: 10px; margin-top: 18px; }
  .button, input[type=submit] { display: inline-flex; align-items: center; justify-content: center; width: auto; min-width: 120px; border: 0; border-radius: 9px; background: #0284c7; color: white; padding: 11px 15px; text-decoration: none; font-size: 14px; font-weight: 700; cursor: pointer; }
  .button:hover, input[type=submit]:hover { background: #0ea5e9; }
  .button-off { background: #334155; }
  .button-off:hover { background: #475569; }
  .button-on { background: #0f766e; }
  .button-on:hover { background: #0d9488; }
  .status-row { display: flex; justify-content: space-between; gap: 12px; color: #a9b8cc; font-size: 14px; padding: 10px 0; border-bottom: 1px solid #26364d; }
  .status-row:last-child { border-bottom: 0; }
  .table-wrap { overflow-x: auto; }
  table { width: 100%; border-collapse: collapse; min-width: 500px; }
  th, td { padding: 12px 14px; border-bottom: 1px solid #26364d; text-align: left; }
  th { color: #9aabc0; font-size: 12px; text-transform: uppercase; letter-spacing: .06em; }
  td { color: #e5edf7; }
  tbody tr:hover { background: #192a41; }
  .notice { padding: 12px 14px; background: #102b3b; border: 1px solid #1e5368; color: #bae6fd; border-radius: 10px; }
  @media (max-width: 600px) {
    .topbar-inner { align-items: flex-start; flex-direction: column; gap: 8px; }
    .nav { width: 100%; gap: 2px; }
    .nav a { padding: 8px 9px; font-size: 13px; }
    .container { padding-top: 25px; }
  }
</style>
)rawliteral";

const char WEB_NAV[] = R"rawliteral(
<header class="topbar">
  <div class="topbar-inner">
    <a class="brand" href="/">Central de Sensores</a>
    <nav class="nav" aria-label="Navegacao principal">
      <a href="/">Painel</a>
      <a href="/led">LEDs</a>
      <a href="/alarme">Alarmes</a>
      <a href="/metrics">Metricas</a>
    </nav>
  </div>
</header>
)rawliteral";

const char WEB_SCRIPT[] = R"rawliteral(
<script>
  async function refreshStatus() {
    try {
      const response = await fetch('/api/status', { cache: 'no-store' });
      if (!response.ok) return;
      const status = await response.json();
      document.querySelectorAll('[data-status]').forEach((element) => {
        const value = status[element.dataset.status];
        if (value === undefined || value === null) return;
        if (element.dataset.format === 'onoff') {
          element.textContent = value ? 'Ativo' : 'Inativo';
        } else if (element.dataset.format === 'override') {
          element.textContent = value ? 'Controle manual ativo' : 'Controle manual inativo';
        } else if (element.dataset.decimals !== undefined) {
          element.textContent = Number(value).toFixed(Number(element.dataset.decimals));
        } else {
          element.textContent = String(value);
        }
      });
    } catch (_) {}
  }
  async function loadPageFragment(url) {
    const response = await fetch(url, { cache: 'no-store' });
    if (!response.ok) return;
    const html = await response.text();
    const nextMain = new DOMParser().parseFromString(html, 'text/html').querySelector('main');
    const currentMain = document.querySelector('main');
    if (nextMain && currentMain) currentMain.replaceWith(nextMain);
    refreshStatus();
  }
  document.addEventListener('submit', (event) => {
    const form = event.target.closest('form[data-async]');
    if (!form) return;
    event.preventDefault();
    const query = new URLSearchParams(new FormData(form));
    const url = `${form.action}?${query.toString()}`;
    loadPageFragment(url).catch(() => {});
  });
  document.addEventListener('click', (event) => {
    const link = event.target.closest('a[data-async]');
    if (!link) return;
    event.preventDefault();
    loadPageFragment(link.href).catch(() => {});
  });
  refreshStatus();
  window.setInterval(refreshStatus, 2000);
</script>
)rawliteral";
