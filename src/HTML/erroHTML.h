#pragma once

const char ERROR_HTML[] = R"rawliteral(
<!DOCTYPE html>
<html lang="pt-BR">
<head>
  <meta charset="utf-8">
  <meta name="viewport" content="width=device-width, initial-scale=1">
  <title>Parâmetro inválido | Central de Sensores</title>
  %WEB_STYLE%
</head>
<body>
  %WEB_NAV%
  <main class="container">
    <section class="page-heading">
      <p class="eyebrow">Não foi possível salvar</p>
      <h1>Parâmetro fora do limite</h1>
      <p class="subtitle">Confira os valores informados e tente novamente.</p>
    </section>
    <a class="button" href="/">Voltar ao painel</a>
  </main>
  %WEB_SCRIPT%
</body>
</html>
)rawliteral";
