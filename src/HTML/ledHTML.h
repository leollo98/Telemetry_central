#pragma once

const char LED_HTML[] = R"rawliteral(
<!DOCTYPE html>
<html lang="pt-BR">
<head>
  <meta charset="utf-8">
  <meta name="viewport" content="width=device-width, initial-scale=1">
  <title>LEDs | Central de Sensores</title>
  %WEB_STYLE%
</head>
<body>
  %WEB_NAV%
  <main class="container">
    <section class="page-heading">
      <p class="eyebrow">Controle de iluminação</p>
      <h1>LEDs</h1>
      <p class="subtitle">Altere o modo de operação e ajuste a cor e intensidade.</p>
    </section>
    <section class="grid">
      <article class="card">
        <div class="metric-label">Iluminação automática</div>
        <div class="metric-value" style="font-size:20px"><span data-status="led_auto" data-format="onoff">%LED_F_LABEL%</span></div>
        <div class="actions"><a class="button button-%LED_F_BUTTON%" data-async href="/led?F%LED_F_STATE%=1">Alternar automático</a></div>
      </article>
      <article class="card">
        <div class="metric-label">Controle manual</div>
        <div class="metric-value" style="font-size:20px"><span data-status="led_override" data-format="override">%LED_O_LABEL%</span></div>
        <div class="actions"><a class="button button-%LED_O_BUTTON%" data-async href="/led?O%LED_O_STATE%=1">Alternar controle manual</a></div>
      </article>
    </section>
    <section class="card section">
      <h2>Cor e intensidade</h2>
      <form action="/led" data-async>
        <div class="form-grid">
          <label>Matiz (0–360°)<input type="number" name="hue" min="0" max="360" value="%HUE%" required></label>
          <label>Saturação (0–100%)<input type="number" name="sat" min="0" max="100" value="%SAT%" required></label>
          <label>Intensidade (0–100%)<input type="number" name="int" min="0" max="100" value="%INT%" required></label>
        </div>
        <div class="actions"><input type="submit" value="Aplicar ajustes"></div>
      </form>
    </section>
    <section class="card section">
      <div class="status-row"><span>Horário</span><strong><span data-status="data_hora">%DATE%</span></strong></div>
      <div class="status-row"><span>Potência atual</span><strong><span data-status="potencia_atual">%POTENCIA_ATUAL%</span>%</strong></div>
      <div class="status-row"><span>Etapa atual</span><strong data-status="etapa_atual">%VEZES_ATUAL%</strong></div>
      <div class="status-row"><span>Duração configurada</span><strong><span data-status="duracao_atual">%DURACAO_ATUAL%</span> min</strong></div>
    </section>
  </main>
  %WEB_SCRIPT%
</body>
</html>
)rawliteral";
