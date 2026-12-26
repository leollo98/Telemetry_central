#pragma once

const char ALARM_HTML[] = R"rawliteral(
<!DOCTYPE html>
<html lang="pt-BR">
<head>
  <meta charset="utf-8">
  <meta name="viewport" content="width=device-width, initial-scale=1">
  <title>Alarmes | Central de Sensores</title>
  %WEB_STYLE%
</head>
<body>
  %WEB_NAV%
  <main class="container">
    <section class="page-heading">
      <p class="eyebrow">Iluminação programada</p>
      <h1>Configurar alarme</h1>
      <p class="subtitle">Defina o horário e a transição gradual da iluminação.</p>
    </section>
    <section class="card">
      <form action="/alarme" data-async>
        <div class="form-grid">
          <label>Hora (0–23)<input type="number" name="hora" min="0" max="23" value="%HORA%" required></label>
          <label>Minuto (0–59)<input type="number" name="minuto" min="0" max="59" value="%MINUTO%" required></label>
          <label>Fade in (minutos)<input type="number" name="fade" min="0" max="59" value="%FADE%" required></label>
          <label>Tempo no máximo (minutos)<input type="number" name="max" min="0" max="59" value="%MAX%" required></label>
        </div>
        <div class="actions"><input type="submit" value="Salvar alarme"></div>
      </form>
    </section>
    <section class="grid section">
      <article class="card"><div class="metric-label">Horário atual</div><div class="metric-value" style="font-size:20px"><span data-status="data_hora">%DATA%</span></div></article>
      <article class="card"><div class="metric-label">Potência atual</div><div class="metric-value"><span data-status="potencia_atual">%POTENCIA%</span> <span class="metric-unit">%</span></div></article>
      <article class="card"><div class="metric-label">Etapa de iluminação</div><div class="metric-value"><span data-status="etapa_atual">%VEZES%</span></div></article>
      <article class="card"><div class="metric-label">Duração configurada</div><div class="metric-value"><span data-status="duracao_atual">%DURACAO%</span> <span class="metric-unit">min</span></div></article>
    </section>
  </main>
  %WEB_SCRIPT%
</body>
</html>
)rawliteral";

const char ESCOLHA_ALARME_INICIO_HTML[] = R"rawliteral(
<!DOCTYPE html>
<html lang="pt-BR">
<head>
  <meta charset="utf-8">
  <meta name="viewport" content="width=device-width, initial-scale=1">
  <title>Alarmes | Central de Sensores</title>
  %WEB_STYLE%
</head>
<body>
  %WEB_NAV%
  <main class="container">
    <section class="page-heading">
      <p class="eyebrow">Iluminação programada</p>
      <h1>Alarmes configurados</h1>
      <p class="subtitle">Consulte os horários cadastrados ou escolha um alarme para editar.</p>
    </section>
    <section class="card">
)rawliteral";

const char ESCOLHA_ALARME_SAVE_HTML[] = R"rawliteral(
      <form action="/alarme" data-async>
        <div class="form-grid">
          <label>Editar alarme (1–8)<input type="number" name="alarme" min="1" max="8" value="1" required></label>
        </div>
        <div class="actions"><input type="submit" value="Abrir configuração"></div>
      </form>
)rawliteral";

const char ESCOLHA_ALARME_MEIO_HTML[] = R"rawliteral(
      <div class="section table-wrap"><table>
  <thead><tr><th>Alarme</th><th>Hora</th><th>Minuto</th><th>Fade in (min)</th><th>Máximo (min)</th></tr></thead>
  <tbody>
)rawliteral";

const char ESCOLHA_ALARME_FINAL_HTML[] = R"rawliteral(
  </tbody>
</table>
      </div>
    </section>
  </main>
  %WEB_SCRIPT%
</body>
</html>
)rawliteral";
