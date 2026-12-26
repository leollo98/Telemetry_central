#pragma once

const char BASE_HTML[] = R"rawliteral(
<!DOCTYPE html>
<html lang="pt-BR">
<head>
  <meta charset="utf-8">
  <meta name="viewport" content="width=device-width, initial-scale=1">
  <title>Painel | Central de Sensores</title>
  %WEB_STYLE%
</head>
<body>
  %WEB_NAV%
  <main class="container">
    <section class="page-heading">
      <p class="eyebrow">Monitoramento ao vivo</p>
      <h1>Painel ambiental</h1>
      <p class="subtitle">Leituras atuais dos sensores conectados a esta central.</p>
    </section>
    <section class="grid" aria-label="Leituras dos sensores">
      <article class="card"><div class="metric-label">Temperatura do quarto</div><div class="metric-value"><span data-status="temp_quarto" data-decimals="1">%TEMP_QUARTO%</span> <span class="metric-unit">°C</span></div></article>
      <article class="card"><div class="metric-label">Temperatura da caixa</div><div class="metric-value"><span data-status="temp_caixa" data-decimals="1">%TEMP_CAIXA%</span> <span class="metric-unit">°C</span></div></article>
      <article class="card"><div class="metric-label">Temperatura do ESP32</div><div class="metric-value"><span data-status="temp_esp" data-decimals="1">%TEMP_ESP%</span> <span class="metric-unit">°C</span></div></article>
      <article class="card"><div class="metric-label">Pressão atmosférica</div><div class="metric-value"><span data-status="pressao" data-decimals="0">%PRESSAO%</span> <span class="metric-unit">Pa</span></div></article>
      <article class="card"><div class="metric-label">Luz lateral</div><div class="metric-value"><span data-status="luz_lateral" data-decimals="1">%LUZ_LATERAL%</span> <span class="metric-unit">lux</span></div></article>
      <article class="card"><div class="metric-label">Luz superior</div><div class="metric-value"><span data-status="luz_superior" data-decimals="1">%LUZ_SUPERIOR%</span> <span class="metric-unit">lux</span></div></article>
      <article class="card"><div class="metric-label">Dióxido de carbono</div><div class="metric-value"><span data-status="co2" data-decimals="0">%CO2%</span> <span class="metric-unit">ppm</span></div></article>
      <article class="card"><div class="metric-label">Umidade</div><div class="metric-value"><span data-status="umidade" data-decimals="1">%HUMIDADE%</span> <span class="metric-unit">%</span></div></article>
    </section>
  </main>
  %WEB_SCRIPT%
</body>
</html>
)rawliteral";
