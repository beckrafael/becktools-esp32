#include "web_server.h"
#include <ESPAsyncWebServer.h>
#include <WebSerial.h>
#include <ArduinoJson.h>
#include <WiFi.h>
#include "wifi_config.h"
#include "main.h"
#include "provisioning.h"
#include "roller_blind.h"

AsyncWebServer server(80);

String getWiFiModeLabel()
{
    if (isStaConnected() && isApEnabled())
    {
        return "STA + AP";
    }
    if (isStaConnected())
    {
        return "STA";
    }
    if (isApEnabled())
    {
        return "AP";
    }
    return "Sem rede";
}

String getWiFiIpAddress()
{
    return isStaConnected() ? WiFi.localIP().toString() : WiFi.softAPIP().toString();
}

String getWiFiNetworkName()
{
    if (isStaConnected())
    {
        return WiFi.SSID();
    }
    return "BeckTools_ESP32";
}

String buildHomePage()
{
    String mode = getWiFiModeLabel();
    String ip = getWiFiIpAddress();
    String networkName = getWiFiNetworkName();
    String html = R"rawliteral(
<!DOCTYPE html>
<html lang='pt-BR'>
<head>
    <meta charset='UTF-8'>
    <meta name='viewport' content='width=device-width, initial-scale=1, maximum-scale=1, user-scalable=no'>
    <title>BeckTools ESP32</title>
    <style>
        :root {
            --card: #fffaf3;
            --surface: #f0e4d3;
            --text: #1f2933;
            --muted: #5f6c7b;
            --accent: #cb6d43;
            --accent-dark: #a84d2c;
            --border: #dfcfb9;
            --shadow: 0 14px 34px rgba(78, 58, 35, 0.12);
        }
        * { box-sizing: border-box; }
        body {
            margin: 0;
            min-height: 100vh;
            font-family: "Segoe UI", sans-serif;
            background: linear-gradient(180deg, #efe3d4 0%, #f7f1e8 42%, #efe6da 100%);
            color: var(--text);
        }
        .page {
            width: min(100%, 440px);
            margin: 0 auto;
            padding: 18px 16px 28px;
        }
        .hero,
        .panel {
            background: var(--card);
            border: 1px solid var(--border);
            border-radius: 24px;
            box-shadow: var(--shadow);
        }
        .hero {
            padding: 20px;
            margin-bottom: 14px;
            position: relative;
            overflow: hidden;
        }
        .hero::after {
            content: "";
            position: absolute;
            inset: auto -32px -48px auto;
            width: 148px;
            height: 148px;
            background: radial-gradient(circle, rgba(203, 109, 67, 0.22) 0%, rgba(203, 109, 67, 0) 72%);
        }
        .eyebrow {
            display: inline-flex;
            align-items: center;
            gap: 8px;
            padding: 8px 12px;
            border-radius: 999px;
            background: var(--surface);
            color: var(--accent-dark);
            font-size: 12px;
            font-weight: 700;
            letter-spacing: 0.08em;
            text-transform: uppercase;
        }
        h1 {
            margin: 14px 0 8px;
            font-size: 28px;
            line-height: 1.05;
        }
        .subtitle {
            margin: 0;
            color: var(--muted);
            font-size: 15px;
            line-height: 1.5;
            max-width: 26ch;
        }
        .panel {
            padding: 18px;
            margin-bottom: 14px;
        }
        .panel h2 {
            margin: 0 0 14px;
            font-size: 18px;
        }
        .wifi-grid {
            display: grid;
            grid-template-columns: repeat(2, minmax(0, 1fr));
            gap: 10px;
        }
        .wifi-item {
            padding: 12px;
            border-radius: 18px;
            background: #fff;
            border: 1px solid var(--border);
        }
        .wifi-item span {
            display: block;
            font-size: 12px;
            color: var(--muted);
            margin-bottom: 6px;
        }
        .wifi-item strong {
            display: block;
            font-size: 15px;
            word-break: break-word;
        }
        .link-button {
            width: 100%;
            min-height: 58px;
            border: 0;
            border-radius: 18px;
            padding: 14px;
            font-size: 16px;
            font-weight: 700;
            cursor: pointer;
            text-decoration: none;
            display: inline-flex;
            align-items: center;
            justify-content: center;
            transition: transform 0.12s ease, opacity 0.12s ease, background 0.12s ease;
            -webkit-tap-highlight-color: transparent;
        }
        .link-button:active {
            transform: scale(0.98);
        }
        .secondary {
            background: #fff;
            color: var(--text);
            border: 1px solid var(--border);
        }
        .hint {
            margin: 10px 0 0;
            color: var(--muted);
            font-size: 13px;
            line-height: 1.45;
        }
        .toggle-row {
            display: flex; align-items: center; justify-content: space-between;
            padding: 14px 16px; border-radius: 18px;
            background: #fff; border: 1px solid var(--border);
        }
        .toggle-row label { font-size: 15px; font-weight: 600; }
        .toggle-row span { font-size: 13px; color: var(--muted); display: block; margin-top: 2px; }
        .toggle {
            position: relative; width: 52px; height: 30px; flex-shrink: 0;
        }
        .toggle input { opacity: 0; width: 0; height: 0; }
        .toggle-thumb {
            position: absolute; inset: 0;
            background: var(--border); border-radius: 999px;
            cursor: pointer; transition: background .2s;
        }
        .toggle-thumb::after {
            content: ''; position: absolute;
            width: 22px; height: 22px; border-radius: 50%;
            background: #fff; top: 4px; left: 4px;
            transition: transform .2s;
            box-shadow: 0 1px 4px rgba(0,0,0,.18);
        }
        .toggle input:checked + .toggle-thumb { background: var(--accent); }
        .toggle input:checked + .toggle-thumb::after { transform: translateX(22px); }
    </style>
</head>
<body>
    <main class='page'>
        <section class='hero'>
            <div class='eyebrow'>Controle local</div>
            <h1>BeckTools ESP32</h1>
            <p class='subtitle'>Painel principal com foco em toque, leitura rápida e acesso direto ao status da rede.</p>
        </section>

        <section class='panel'>
            <h2>Wi-Fi atual</h2>
            <div class='wifi-grid'>
                <div class='wifi-item'>
                    <span>Modo</span>
                    <strong>%MODE%</strong>
                </div>
                <div class='wifi-item'>
                    <span>Rede</span>
                    <strong>%NETWORK%</strong>
                </div>
                <div class='wifi-item'>
                    <span>IP</span>
                    <strong>%IP%</strong>
                </div>
            </div>
            <p class='hint'>Essas informações continuam disponíveis para a próxima tela de configuração.</p>
        </section>

        <section class='panel'>
            <h2>Teste</h2>
            <div class='toggle-row'>
                <div>
                    <label for='led-toggle'>LED de teste</label>
                    <span>Liga o LED da porta GPIO 02 para identificar o dispositivo</span>
                </div>
                <label class='toggle'>
                    <input type='checkbox' id='led-toggle' onchange='setLed(this.checked)'>
                    <span class='toggle-thumb'></span>
                </label>
            </div>
        </section>

        <a class='link-button secondary' href='/config'>Abrir configuracao Wi-Fi</a>
    </main>

    <script>
        async function setLed(on) {
            await fetch('/led?state=' + (on ? '1' : '0'));
        }
    </script>
</body>
</html>
 )rawliteral";

    html.replace("%MODE%", mode);
    html.replace("%IP%", ip);
    html.replace("%NETWORK%", networkName);
    return html;
}

String buildConfigPage()
{
    String mode = getWiFiModeLabel();
    String ip = getWiFiIpAddress();
    String networkName = getWiFiNetworkName();
    String html = R"rawliteral(
<!DOCTYPE html>
<html lang='pt-BR'>
<head>
    <meta charset='UTF-8'>
    <meta name='viewport' content='width=device-width, initial-scale=1, maximum-scale=1, user-scalable=no'>
    <title>Configurar Wi-Fi</title>
    <style>
        :root {
            --bg: #f4efe7;
            --card: #fffaf3;
            --text: #1f2933;
            --muted: #5f6c7b;
            --accent: #cb6d43;
            --border: #dfcfb9;
            --shadow: 0 14px 34px rgba(78, 58, 35, 0.12);
        }
        * { box-sizing: border-box; }
        body {
            margin: 0;
            min-height: 100vh;
            font-family: "Segoe UI", sans-serif;
            background: linear-gradient(180deg, #efe3d4 0%, #f7f1e8 100%);
            color: var(--text);
        }
        main {
            width: min(100%, 440px);
            margin: 0 auto;
            padding: 18px 16px 28px;
        }
        .card {
            background: var(--card);
            border: 1px solid var(--border);
            border-radius: 24px;
            padding: 20px;
            box-shadow: var(--shadow);
        }
        h1 {
            margin: 0 0 8px;
            font-size: 28px;
        }
        p {
            margin: 0 0 14px;
            color: var(--muted);
            line-height: 1.5;
        }
        .status {
            display: grid;
            grid-template-columns: repeat(2, minmax(0, 1fr));
            gap: 10px;
            margin: 18px 0;
        }
        .status div {
            border: 1px solid var(--border);
            border-radius: 16px;
            padding: 12px;
            background: #fff;
        }
        .status span {
            display: block;
            font-size: 12px;
            color: var(--muted);
            margin-bottom: 6px;
        }
        .status strong {
            word-break: break-word;
        }
        input {
            width: 100%;
            border: 1px solid var(--border);
            border-radius: 16px;
            padding: 15px 14px;
            font-size: 16px;
            margin-bottom: 10px;
            background: #fff;
        }
        button,
        a {
            width: 100%;
            min-height: 56px;
            border: 0;
            border-radius: 18px;
            padding: 14px;
            font-size: 16px;
            font-weight: 700;
            text-decoration: none;
            display: inline-flex;
            align-items: center;
            justify-content: center;
        }
        button {
            background: var(--accent);
            color: #fff;
            margin-top: 4px;
        }
        a {
            margin-top: 10px;
            background: #fff;
            color: var(--text);
            border: 1px solid var(--border);
        }
        #m {
            margin-top: 12px;
            min-height: 24px;
            font-weight: 700;
            padding: 12px 14px;
            border-radius: 14px;
            background: #fff;
            border: 1px solid var(--border);
            display: none;
        }
        #provision-result {
            display: none;
            margin-top: 12px;
            padding: 14px;
            border-radius: 16px;
            background: #fff;
            border: 1px solid var(--border);
        }
        #provision-result a {
            margin-top: 12px;
            min-height: 48px;
        }
        .feedback-error {
            color: #9f2d2d;
            border-color: #e5b6b6 !important;
            background: #fff5f5 !important;
        }
        .feedback-success {
            color: #1d5f42;
            border-color: #b8dac7 !important;
            background: #f4fbf6 !important;
        }
        .feedback-progress {
            color: #7a4a12;
            border-color: #ead0a8 !important;
            background: #fff8ee !important;
        }
    </style>
</head>
<body>
    <main>
        <section class='card'>
            <h1>Configurar Wi-Fi</h1>
            <p>Atualize a rede do dispositivo sem perder a visibilidade do modo atual e do endereco em uso.</p>

            <div class='status'>
                <div><span>Modo</span><strong>%MODE%</strong></div>
                <div><span>Rede</span><strong>%NETWORK%</strong></div>
                <div><span>IP</span><strong>%IP%</strong></div>
                <div><span>Status</span><strong>Provisionamento</strong></div>
            </div>

            <input id='s' placeholder='SSID'>
            <input id='p' placeholder='Senha' type='password'>
            <button onclick='saveConfig()'>Salvar e reiniciar</button>
            <div id='m'></div>
            <div id='provision-result'>
                <div id='provision-text'></div>
                <a id='new-ip-link' href='#' target='_blank' rel='noreferrer'>Abrir novo endereco</a>
            </div>
            <a href='/'>Voltar ao painel</a>
        </section>
    </main>

    <script>
        let provisioningPoller = null;
        let provisioningFailureCount = 0;

        function setFeedback(text, tone) {
            const message = document.getElementById('m');
            message.textContent = text;
            message.style.display = text ? 'block' : 'none';
            message.className = '';
            if (tone) {
                message.classList.add(tone);
            }
        }

        function hideProvisionResult() {
            const resultCard = document.getElementById('provision-result');
            resultCard.className = '';
            resultCard.style.display = 'none';
        }

        function showProvisionSuccess(payload) {
            const resultCard = document.getElementById('provision-result');
            const resultText = document.getElementById('provision-text');
            const newIpLink = document.getElementById('new-ip-link');

            resultText.textContent = 'Novo IP: ' + payload.ip + '. Conecte seu celular na rede ' + payload.network + ' antes de abrir o link.';
            newIpLink.href = payload.url;
            newIpLink.textContent = payload.url;
            newIpLink.style.display = 'inline-flex';
            resultCard.className = 'feedback-success';
            resultCard.style.display = 'block';
        }

        function showProvisionError(text) {
            const resultCard = document.getElementById('provision-result');
            const resultText = document.getElementById('provision-text');
            const newIpLink = document.getElementById('new-ip-link');

            resultText.textContent = text;
            newIpLink.style.display = 'none';
            resultCard.className = 'feedback-error';
            resultCard.style.display = 'block';
        }

        function stopProvisioningPoller() {
            if (provisioningPoller !== null) {
                clearInterval(provisioningPoller);
                provisioningPoller = null;
            }
        }

        async function pollProvisioningStatus() {
            try {
                const response = await fetch('/provision_status', { cache: 'no-store' });
                const payload = await response.json();
                provisioningFailureCount = 0;

                if (payload.state === 'connecting') {
                    setFeedback(payload.message || 'Tentando conectar...', 'feedback-progress');
                    return;
                }

                if (payload.state === 'idle') {
                    setFeedback(payload.message || 'Aguardando nova tentativa de conexao.', 'feedback-progress');
                    return;
                }

                stopProvisioningPoller();

                if (payload.state === 'success') {
                    setFeedback(payload.message || 'Conectado com sucesso.', 'feedback-success');
                    showProvisionSuccess(payload);
                    return;
                }

                if (payload.state === 'error') {
                    setFeedback(payload.message || 'Falha ao conectar na rede.', 'feedback-error');
                    showProvisionError(payload.message || 'Falha ao conectar na rede.');
                    return;
                }
            } catch (error) {
                provisioningFailureCount += 1;
                if (provisioningFailureCount >= 4) {
                    stopProvisioningPoller();
                    setFeedback('Falha ao obter retorno do dispositivo. Ele pode ter perdido a conexao ou reiniciado.', 'feedback-error');
                    showProvisionError('Falha ao obter retorno do dispositivo. Ele pode ter perdido a conexao ou reiniciado.');
                    return;
                }

                setFeedback('Aguardando resposta do dispositivo...', 'feedback-progress');
            }
        }

        async function saveConfig() {
            stopProvisioningPoller();
            hideProvisionResult();
            provisioningFailureCount = 0;
            setFeedback('Enviando credenciais...', 'feedback-progress');

            try {
                const response = await fetch('/save', {
                    method: 'POST',
                    headers: { 'Content-Type': 'application/json' },
                    body: JSON.stringify({
                        ssid: document.getElementById('s').value,
                        password: document.getElementById('p').value
                    })
                });
                const payload = await response.json();

                if (!response.ok || !payload.success) {
                    setFeedback(payload.message || 'Nao foi possivel iniciar a conexao.', 'feedback-error');
                    showProvisionError(payload.message || 'Nao foi possivel iniciar a conexao.');
                    return;
                }

                setFeedback(payload.message || 'Tentando conectar na nova rede...', 'feedback-progress');
                provisioningPoller = setInterval(pollProvisioningStatus, 1000);
                await pollProvisioningStatus();
            } catch (error) {
                setFeedback('Falha ao comunicar com o dispositivo. Confira se voce ainda esta conectado ao AP.', 'feedback-error');
                showProvisionError('Falha ao comunicar com o dispositivo. Confira se voce ainda esta conectado ao AP.');
            }
        }
    </script>
</body>
</html>
 )rawliteral";

    html.replace("%MODE%", mode);
    html.replace("%IP%", ip);
    html.replace("%NETWORK%", networkName);
    return html;
}

String buildRollerBlindPage()
{
    return R"rawliteral(
<!DOCTYPE html>
<html lang='pt-BR'>
<head>
    <meta charset='UTF-8'>
    <meta name='viewport' content='width=device-width, initial-scale=1, maximum-scale=1, user-scalable=no'>
    <title>Persiana</title>
    <style>
        :root {
            --bg: #f4efe7;
            --card: #fffaf3;
            --surface: #f0e4d3;
            --text: #1f2933;
            --muted: #5f6c7b;
            --accent: #cb6d43;
            --accent-dark: #a84d2c;
            --border: #dfcfb9;
            --success: #2f6f4f;
            --danger: #9f2d2d;
            --shadow: 0 14px 34px rgba(78,58,35,0.12);
        }
        * { box-sizing: border-box; }
        body {
            margin: 0;
            min-height: 100vh;
            font-family: "Segoe UI", sans-serif;
            background: linear-gradient(180deg,#efe3d4 0%,#f7f1e8 42%,#efe6da 100%);
            color: var(--text);
        }
        .page { width: min(100%, 440px); margin: 0 auto; padding: 18px 16px 28px; }
        .hero, .panel {
            background: var(--card);
            border: 1px solid var(--border);
            border-radius: 24px;
            box-shadow: var(--shadow);
        }
        .hero { padding: 20px; margin-bottom: 14px; }
        .eyebrow {
            display: inline-flex; align-items: center; gap: 8px;
            padding: 8px 12px; border-radius: 999px;
            background: var(--surface); color: var(--accent-dark);
            font-size: 12px; font-weight: 700; letter-spacing: .08em; text-transform: uppercase;
        }
        h1 { margin: 14px 0 8px; font-size: 28px; line-height: 1.05; }
        .subtitle { margin: 0; color: var(--muted); font-size: 15px; line-height: 1.5; }
        .panel { padding: 18px; margin-bottom: 14px; }
        .panel h2 { margin: 0 0 14px; font-size: 18px; }
        .grid2 { display: grid; grid-template-columns: 1fr 1fr; gap: 10px; }
        .grid3 { display: grid; grid-template-columns: 1fr 1fr 1fr; gap: 10px; }
        button, a.btn {
            width: 100%; min-height: 56px; border: 0; border-radius: 18px;
            padding: 14px; font-size: 16px; font-weight: 700;
            cursor: pointer; text-decoration: none;
            display: inline-flex; align-items: center; justify-content: center;
            transition: transform .12s, opacity .12s;
            -webkit-tap-highlight-color: transparent;
        }
        button:active, a.btn:active { transform: scale(.98); }
        .primary   { background: var(--accent); color: #fff; }
        .secondary { background: #fff; color: var(--text); border: 1px solid var(--border); }
        .danger    { background: var(--danger); color: #fff; }
        .status-bar {
            margin-top: 14px; padding: 14px 16px; border-radius: 18px;
            background: #fff; border: 1px solid var(--border);
            color: var(--success); font-weight: 700;
        }
        .position-display {
            display: flex; align-items: center; justify-content: space-between;
            padding: 14px 16px; border-radius: 18px;
            background: #fff; border: 1px solid var(--border);
            margin-bottom: 14px;
        }
        .position-display span { color: var(--muted); font-size: 14px; }
        .position-display strong { font-size: 24px; }
        .slider-row { display: flex; align-items: center; gap: 12px; margin-top: 4px; }
        input[type=range] {
            flex: 1; accent-color: var(--accent);
            height: 6px; border-radius: 4px; cursor: pointer;
        }
        .slider-val { min-width: 3ch; text-align: right; font-weight: 700; }
        .hint { margin: 10px 0 0; color: var(--muted); font-size: 13px; line-height: 1.45; }
        .speed-list { display: grid; grid-template-columns: repeat(3, minmax(0, 1fr)); gap: 10px; }
        .speed-list button { min-height: 52px; padding: 10px 8px; font-size: 15px; }
        .speed-custom { display: flex; gap: 8px; margin-top: 10px; }
        .speed-custom input {
            flex: 1; min-height: 52px; padding: 0 14px;
            border-radius: 18px; border: 1px solid var(--border);
            background: #fff; font-size: 16px; color: var(--text); outline: none;
        }
        .speed-custom input:focus { border-color: var(--accent); }
        .speed-custom button { flex: 0 0 auto; width: auto; padding: 0 20px; min-height: 52px; font-size: 15px; }
        .toggle-row {
            display: flex; align-items: center; justify-content: space-between;
            padding: 14px 16px; border-radius: 18px;
            background: #fff; border: 1px solid var(--border);
            margin-bottom: 10px;
        }
        .toggle-row label { font-size: 15px; font-weight: 600; }
        .toggle-row span { font-size: 13px; color: var(--muted); display: block; margin-top: 2px; }
        .toggle {
            position: relative; width: 52px; height: 30px; flex-shrink: 0;
        }
        .toggle input { opacity: 0; width: 0; height: 0; }
        .toggle-thumb {
            position: absolute; inset: 0;
            background: var(--border); border-radius: 999px;
            cursor: pointer; transition: background .2s;
        }
        .toggle-thumb::after {
            content: ''; position: absolute;
            width: 22px; height: 22px; border-radius: 50%;
            background: #fff; top: 4px; left: 4px;
            transition: transform .2s;
            box-shadow: 0 1px 4px rgba(0,0,0,.18);
        }
        .toggle input:checked + .toggle-thumb { background: var(--accent); }
        .toggle input:checked + .toggle-thumb::after { transform: translateX(22px); }
    </style>
</head>
<body>
<main class='page'>
    <section class='hero'>
        <div class='eyebrow'>Persiana</div>
        <h1>Roller Blind</h1>
        <p class='subtitle'>Controle de posicao, limites e movimento manual.</p>
    </section>

    <div class='position-display'>
        <span>Posicao atual</span>
        <strong><span id='pct'>--</span>%</strong>
    </div>

    <section class='panel'>
        <h2>Posicao</h2>
        <div class='slider-row'>
            <input type='range' id='slider' min='0' max='100' value='0'
                   oninput="document.getElementById('sliderVal').textContent=this.value">
            <span class='slider-val' id='sliderVal'>0</span>%
        </div>
        <div style='margin-top:12px'>
            <button class='primary' onclick='setPosition()'>Ir para posicao</button>
        </div>
        <p class='hint'>Arraste para a posicao desejada e toque em "Ir para posicao".</p>
    </section>

    <section class='panel'>
        <h2>Acoes rapidas</h2>
        <div class='grid2'>
            <button class='primary'  onclick="cmd('/rb/open')">Abrir</button>
            <button class='secondary' onclick="cmd('/rb/close')">Fechar</button>
            <button class='secondary' onpointerdown="holdStart('/rb/up')"   onpointerup='holdEnd()' onpointerleave='holdEnd()'>&#9650; Subir</button>
            <button class='secondary' onpointerdown="holdStart('/rb/down')" onpointerup='holdEnd()' onpointerleave='holdEnd()'>&#9660; Descer</button>
        </div>
        <div style='margin-top:10px'>
            <button class='danger' onclick="cmd('/rb/stop')">Parar</button>
        </div>
        <div class='status-bar' id='status'>Pronto</div>
    </section>

    <section class='panel'>
        <h2>Configuracao</h2>
        <div class='toggle-row'>
            <div>
                <label for='invert-toggle'>Inverter direcao</label>
                <span>Use quando o motor esta montado ao contrario</span>
            </div>
            <label class='toggle'>
                <input type='checkbox' id='invert-toggle' onchange='setInvert(this.checked)'>
                <span class='toggle-thumb'></span>
            </label>
        </div>
        <div class='grid2'>
            <button class='secondary' onclick='confirmAction("/rb/set_zero", "Marcar como zero (aberto)?")'>
                Definir Zero
            </button>
            <button class='secondary' onclick='confirmAction("/rb/set_limit", "Marcar posicao atual como limite (fechado)?")'>
                Definir Limite
            </button>
        </div>
        <p class='hint'>"Definir Zero" marca a posicao atual como 0% (aberto). "Definir Limite" marca como 100% (fechado).</p>
    </section>

    <section class='panel'>
        <h2>Velocidade</h2>
        <div class='speed-list'>
            <button class='secondary' onclick='setSpeed(1000)'>1000</button>
            <button class='secondary' onclick='setSpeed(2000)'>2000</button>
            <button class='secondary' onclick='setSpeed(3000)'>3000</button>
        </div>
        <div class='speed-custom'>
            <input type='number' id='speed-input' placeholder='ex: 3000' min='100' max='20000'>
            <button class='primary' onclick='setSpeedCustom()'>OK</button>
        </div>
        <p class='hint'>Valores em passos/segundo. Valor padrao: 800.</p>
    </section>

    <a class='btn secondary' href='/'>Voltar</a>
</main>
<script>
    let holdTimer = null;

    async function cmd(path, label) {
        const res = await fetch(path);
        const bar = document.getElementById('status');
        bar.textContent = res.ok ? (label || path.split('/').pop()) : 'Erro: ' + res.status;
        refreshStatus();
    }

    function holdStart(path) {
        cmd(path);
        holdTimer = setInterval(() => cmd(path), 500);
    }

    function holdEnd() {
        if (holdTimer) { clearInterval(holdTimer); holdTimer = null; }
        cmd('/rb/stop');
    }

    async function setPosition() {
        const pct = document.getElementById('slider').value;
        const res = await fetch('/rb/set_position?pct=' + pct);
        document.getElementById('status').textContent = res.ok ? ('Indo para ' + pct + '%') : 'Erro';
        refreshStatus();
    }

    function confirmAction(path, msg) {
        if (confirm(msg)) cmd(path);
    }

    async function setSpeed(speed) {
        const res = await fetch('/rb/set_speed?speed=' + speed);
        document.getElementById('status').textContent = res.ok ? 'Velocidade: ' + speed + ' steps/s' : 'Erro ao definir velocidade';
    }

    async function setSpeedCustom() {
        const val = parseInt(document.getElementById('speed-input').value);
        if (!val || val < 100) { document.getElementById('status').textContent = 'Valor invalido (minimo 100)'; return; }
        await setSpeed(val);
    }

    async function setInvert(checked) {
        const res = await fetch('/rb/set_invert?invert=' + (checked ? '1' : '0'));
        document.getElementById('status').textContent = res.ok
            ? (checked ? 'Direcao invertida' : 'Direcao normal')
            : 'Erro ao salvar';
    }

    async function refreshStatus() {
        try {
            const res = await fetch('/rb/status');
            const d   = await res.json();
            document.getElementById('pct').textContent = d.percent;
            const cb = document.getElementById('invert-toggle');
            if (cb && typeof d.inverted !== 'undefined') cb.checked = d.inverted;
        } catch(e) {}
    }

    setInterval(refreshStatus, 1000);
    refreshStatus();
</script>
</body>
</html>
)rawliteral";
}

void setupWebServer()
{
    pinMode(LED_PIN, OUTPUT);
    digitalWrite(LED_PIN, LOW);

    // Home page with motor controls
    server.on("/", HTTP_GET, [](AsyncWebServerRequest *request)
              {
        Serial.println("GET /");
        request->send(200, "text/html", buildHomePage()); });

    // Simple test route
    server.on("/test", HTTP_GET, [](AsyncWebServerRequest *request)
              {
        Serial.println("GET /test");
        request->send(200, "text/plain", "OK"); });

    // Config page
    server.on("/config", HTTP_GET, [](AsyncWebServerRequest *request)
              {
        Serial.println("GET /config");
        request->send(200, "text/html", buildConfigPage()); });

    server.on("/wifi_status", HTTP_GET, [](AsyncWebServerRequest *request)
              {
        JsonDocument doc;
        doc["mode"] = getWiFiModeLabel();
        doc["network"] = getWiFiNetworkName();
        doc["ip"] = getWiFiIpAddress();
        String response;
        serializeJson(doc, response);
        request->send(200, "application/json", response); });

    server.on("/provision_status", HTTP_GET, [](AsyncWebServerRequest *request)
              {
        JsonDocument doc;
        doc["state"] = getProvisioningStateLabel();
        doc["message"] = provisioningMessage;

        if (provisioningState == PROVISION_SUCCESS) {
            doc["ip"] = provisionedIp;
            doc["network"] = provisionedNetwork;
            doc["url"] = String("http://") + provisionedIp + "/";
        }

        String response;
        serializeJson(doc, response);
        request->send(200, "application/json", response); });

    // Save API
    server.on("/save", HTTP_POST, [](AsyncWebServerRequest *request)
              { Serial.println("POST /save"); }, NULL, [](AsyncWebServerRequest *request, uint8_t *data, size_t len, size_t index, size_t total)
              {
        Serial.print("POST body len: ");
        Serial.println(len);

        if (total == 0 || len == 0) {
            request->send(400, "application/json", "{\"success\":false,\"message\":\"Corpo ausente\"}");
            return;
        }

        String *body = reinterpret_cast<String*>(request->_tempObject);
        if (index == 0 || body == nullptr) {
            delete body;
            body = new String();
            request->_tempObject = body;
        }

        body->concat(reinterpret_cast<const char*>(data), len);

        if (index + len != total) {
            return;
        }

        JsonDocument doc;
        DeserializationError error = deserializeJson(doc, *body);
        delete body;
        request->_tempObject = nullptr;
        if (error) {
            request->send(400, "application/json", "{\"success\":false,\"message\":\"JSON invalido\"}");
            return;
        }

        String ssid = doc["ssid"];
        String pwd = doc["password"];
        
        Serial.print("SSID: ");
        Serial.println(ssid);
        Serial.print("PWD: ");
        Serial.println(pwd);
        
        if (ssid.length() > 0 && pwd.length() > 0) {
            if (provisioningState == PROVISION_CONNECTING) {
                request->send(409, "application/json", "{\"success\":false,\"message\":\"Ja existe uma tentativa de conexao em andamento\"}");
                return;
            }

            JsonDocument responseDoc;
            responseDoc["success"] = true;
            responseDoc["message"] = "Credenciais salvas. Tentando conectar na nova rede...";

            String response;
            serializeJson(responseDoc, response);
            beginProvisioningConnection(ssid, pwd);
            request->send(200, "application/json", response);
        } else {
            request->send(400, "application/json", "{\"success\":false,\"message\":\"SSID e senha nao podem ficar vazios\"}");
        } });

    // Roller blind page
    server.on("/roller-blind", HTTP_GET, [](AsyncWebServerRequest *request)
              { request->send(200, "text/html", buildRollerBlindPage()); });

    // Roller blind API
    server.on("/rb/open", HTTP_GET, [](AsyncWebServerRequest *request)
              {
        rollerBlind.open();
        request->send(200, "text/plain", "OK"); });
    server.on("/rb/close", HTTP_GET, [](AsyncWebServerRequest *request)
              {
        rollerBlind.close();
        request->send(200, "text/plain", "OK"); });
    server.on("/rb/up", HTTP_GET, [](AsyncWebServerRequest *request)
              {
        rollerBlind.moveUp();
        request->send(200, "text/plain", "OK"); });
    server.on("/rb/down", HTTP_GET, [](AsyncWebServerRequest *request)
              {
        rollerBlind.moveDown();
        request->send(200, "text/plain", "OK"); });
    server.on("/rb/stop", HTTP_GET, [](AsyncWebServerRequest *request)
              {
        rollerBlind.stop();
        request->send(200, "text/plain", "OK"); });
    server.on("/rb/set_speed", HTTP_GET, [](AsyncWebServerRequest *request)
              {
        if (request->hasParam("speed")) {
            uint32_t speed = (uint32_t)request->getParam("speed")->value().toInt();
            if (speed >= 100) {
                rollerBlind.setSpeed(speed);
                request->send(200, "text/plain", "OK");
                return;
            }
        }
        request->send(400, "text/plain", "Invalid"); });
    server.on("/rb/set_zero", HTTP_GET, [](AsyncWebServerRequest *request)
              {
        rollerBlind.setZero();
        request->send(200, "text/plain", "OK"); });
    server.on("/rb/set_limit", HTTP_GET, [](AsyncWebServerRequest *request)
              {
        rollerBlind.setMaxSteps(rollerBlind.getPosition());
        request->send(200, "text/plain", "OK"); });
    server.on("/rb/set_position", HTTP_GET, [](AsyncWebServerRequest *request)
              {
        if (request->hasParam("pct")) {
            uint8_t pct = (uint8_t)constrain(request->getParam("pct")->value().toInt(), 0, 100);
            rollerBlind.setPosition(pct);
            request->send(200, "text/plain", "OK");
            return;
        }
        request->send(400, "text/plain", "Missing pct"); });
    server.on("/rb/status", HTTP_GET, [](AsyncWebServerRequest *request)
              {
        JsonDocument doc;
        doc["percent"]  = rollerBlind.getPercent();
        doc["position"] = rollerBlind.getPosition();
        doc["moving"]   = rollerBlind.isMoving();
        doc["inverted"] = rollerBlind.getInvertDirection();
        String out; serializeJson(doc, out);
        request->send(200, "application/json", out); });
    server.on("/rb/set_invert", HTTP_GET, [](AsyncWebServerRequest *request)
              {
        if (request->hasParam("invert")) {
            bool invert = request->getParam("invert")->value() == "1";
            rollerBlind.setInvertDirection(invert);
            request->send(200, "text/plain", "OK");
            return;
        }
        request->send(400, "text/plain", "Missing invert"); });

    // LED test route
    server.on("/led", HTTP_GET, [](AsyncWebServerRequest *request)
              {
        if (request->hasParam("state")) {
            bool on = request->getParam("state")->value() == "1";
            digitalWrite(LED_PIN, on ? HIGH : LOW);
            Serial.printf("[LED] GPIO %d -> %s\n", LED_PIN, on ? "HIGH (on)" : "LOW (off)");
            request->send(200, "text/plain", "OK");
            return;
        }
        request->send(400, "text/plain", "Missing state"); });

    // WebSerial — acessível em /webserial
    WebSerial.begin(&server);

    // Start
    server.begin();
    Serial.println("Server started");
}

void loopWebServer()
{
    WebSerial.loop();
}
