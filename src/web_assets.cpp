#include "web_assets.hpp"

namespace lst::web_assets {

std::string_view operator_html() {
    return R"HTML(
<!DOCTYPE html>
<html lang="en">
<head>
  <meta charset="utf-8" />
  <meta name="viewport" content="width=device-width, initial-scale=1" />
  <title>Live Sermon Translation</title>
  <style>
    :root {
      color-scheme: light;
      --bg: #f3efe5;
      --panel: #fffaf1;
      --ink: #1d1b18;
      --accent: #8f3d18;
      --accent-soft: #d88f4f;
      --line: #d9ccb8;
      --muted: #6a655d;
    }
    * { box-sizing: border-box; }
    body {
      margin: 0;
      font-family: "Avenir Next", "Segoe UI", sans-serif;
      background:
        radial-gradient(circle at top right, rgba(216, 143, 79, 0.18), transparent 28%),
        linear-gradient(180deg, #f6f1e8 0%, var(--bg) 100%);
      color: var(--ink);
    }
    main {
      max-width: 1100px;
      margin: 0 auto;
      padding: 32px 20px 64px;
      display: grid;
      gap: 20px;
    }
    .hero {
      display: grid;
      gap: 8px;
    }
    h1 {
      margin: 0;
      font-size: clamp(2rem, 5vw, 3.4rem);
      letter-spacing: -0.04em;
    }
    .subtitle {
      color: var(--muted);
      max-width: 60ch;
      line-height: 1.5;
    }
    .grid {
      display: grid;
      grid-template-columns: repeat(auto-fit, minmax(280px, 1fr));
      gap: 20px;
    }
    .panel {
      background: rgba(255, 250, 241, 0.92);
      border: 1px solid var(--line);
      border-radius: 22px;
      padding: 20px;
      box-shadow: 0 18px 40px rgba(54, 35, 14, 0.07);
      backdrop-filter: blur(10px);
    }
    .panel h2 {
      margin-top: 0;
      font-size: 1.15rem;
    }
    label {
      display: grid;
      gap: 6px;
      margin-bottom: 14px;
      font-size: 0.95rem;
      color: var(--muted);
    }
    select, input, textarea, button {
      font: inherit;
    }
    select, input, textarea {
      width: 100%;
      padding: 12px 14px;
      border-radius: 14px;
      border: 1px solid var(--line);
      background: white;
      color: var(--ink);
    }
    textarea {
      min-height: 110px;
      resize: vertical;
    }
    .buttons {
      display: flex;
      gap: 10px;
      flex-wrap: wrap;
    }
    button {
      border: 0;
      border-radius: 999px;
      padding: 12px 16px;
      cursor: pointer;
      background: var(--accent);
      color: white;
      font-weight: 600;
    }
    button.secondary {
      background: #efe1cd;
      color: var(--ink);
    }
    .status-row {
      display: grid;
      grid-template-columns: repeat(auto-fit, minmax(130px, 1fr));
      gap: 12px;
    }
    .metric {
      padding: 12px;
      border-radius: 16px;
      background: #f7ede0;
      border: 1px solid var(--line);
    }
    .metric strong {
      display: block;
      font-size: 1.2rem;
      margin-top: 4px;
    }
    .caption-box {
      min-height: 96px;
      padding: 14px;
      border-radius: 16px;
      background: #fcf7ef;
      border: 1px dashed var(--line);
      white-space: pre-wrap;
    }
    a {
      color: var(--accent);
    }
  </style>
</head>
<body>
  <main>
    <section class="hero">
      <h1>Live Sermon Translation</h1>
      <div class="subtitle">Run everything locally, choose the sermon language manually, project the translated captions in a second browser window, and keep theological terms consistent through the glossary layer.</div>
    </section>

    <section class="grid">
      <article class="panel">
        <h2>Session Control</h2>
        <label>Source language
          <select id="source-language">
            <option value="ar">Arabic</option>
            <option value="en">English</option>
          </select>
        </label>
        <label>Target language
          <select id="target-language">
            <option value="en">English</option>
            <option value="ar">Arabic</option>
          </select>
        </label>
        <label>Mode
          <select id="mode">
            <option value="fast">Fast</option>
            <option value="standard">Standard</option>
          </select>
        </label>
        <label>Microphone label
          <input id="microphone" placeholder="default" />
        </label>
        <div class="buttons">
          <button id="save-button">Save Settings</button>
          <button id="start-button">Start Session</button>
          <button id="stop-button" class="secondary">Stop Session</button>
        </div>
      </article>

      <article class="panel">
        <h2>Projection</h2>
        <p>Open the projection page on the church display and make that browser fullscreen.</p>
        <div class="buttons">
          <button id="projection-button" class="secondary">Open Projection View</button>
        </div>
        <p><a href="/projection" target="_blank" rel="noreferrer">/projection</a></p>
      </article>
    </section>

    <section class="panel">
      <h2>Runtime Status</h2>
      <div class="status-row">
        <div class="metric">Session<strong id="running-state">stopped</strong></div>
        <div class="metric">Speech-to-text<strong id="transcription-backend">demo</strong></div>
        <div class="metric">Translation<strong id="translation-backend">demo</strong></div>
      </div>
    </section>

    <section class="grid">
      <article class="panel">
        <h2>Live Transcript</h2>
        <div class="caption-box" id="latest-transcript"></div>
      </article>
      <article class="panel">
        <h2>Live Translation</h2>
        <div class="caption-box" id="latest-translation"></div>
      </article>
    </section>

    <section class="panel">
      <h2>Demo Phrase Input</h2>
      <p>Use this to validate the full caption flow before wiring a real microphone + `whisper.cpp` backend.</p>
      <label>Phrase
        <textarea id="demo-phrase" placeholder="Type an Arabic or English sermon phrase here..."></textarea>
      </label>
      <div class="buttons">
        <button id="demo-button">Send Phrase</button>
      </div>
    </section>
  </main>

  <script>
    const source = document.getElementById('source-language');
    const target = document.getElementById('target-language');
    const mode = document.getElementById('mode');
    const microphone = document.getElementById('microphone');
    const running = document.getElementById('running-state');
    const transcriptionBackend = document.getElementById('transcription-backend');
    const translationBackend = document.getElementById('translation-backend');
    const latestTranscript = document.getElementById('latest-transcript');
    const latestTranslation = document.getElementById('latest-translation');
    const demoPhrase = document.getElementById('demo-phrase');

    async function fetchJson(url, options) {
      const response = await fetch(url, {
        headers: { 'Content-Type': 'application/json' },
        ...options
      });
      return response.json();
    }

    async function refresh() {
      const status = await fetchJson('/api/status');
      running.textContent = status.running ? 'running' : 'stopped';
      transcriptionBackend.textContent = status.transcription_backend;
      translationBackend.textContent = status.translation_backend;
      latestTranscript.textContent = status.latest_transcript || 'Waiting for audio...';
      latestTranslation.textContent = status.latest_translation || 'Waiting for translation...';
      source.value = status.source_language;
      target.value = status.target_language;
      mode.value = status.mode;
      microphone.value = status.microphone;
    }

    document.getElementById('save-button').addEventListener('click', async () => {
      await fetchJson('/api/settings', {
        method: 'POST',
        body: JSON.stringify({
          source_language: source.value,
          target_language: target.value,
          mode: mode.value,
          microphone: microphone.value
        })
      });
      await refresh();
    });

    document.getElementById('start-button').addEventListener('click', async () => {
      await fetchJson('/api/start', { method: 'POST', body: '{}' });
      await refresh();
    });

    document.getElementById('stop-button').addEventListener('click', async () => {
      await fetchJson('/api/stop', { method: 'POST', body: '{}' });
      await refresh();
    });

    document.getElementById('demo-button').addEventListener('click', async () => {
      await fetchJson('/api/demo/phrase', {
        method: 'POST',
        body: JSON.stringify({ text: demoPhrase.value })
      });
      demoPhrase.value = '';
      await refresh();
    });

    document.getElementById('projection-button').addEventListener('click', () => {
      window.open('/projection', '_blank', 'noopener');
    });

    refresh();
    setInterval(refresh, 1500);
  </script>
</body>
</html>
  )HTML";
}

std::string_view projection_html() {
    return R"HTML(
<!DOCTYPE html>
<html lang="en">
<head>
  <meta charset="utf-8" />
  <meta name="viewport" content="width=device-width, initial-scale=1" />
  <title>Projection</title>
  <style>
    :root {
      color-scheme: dark;
      --bg: #120f0b;
      --ink: #fff6ea;
      --accent: #f0c58a;
      --muted: rgba(255, 246, 234, 0.72);
    }
    * { box-sizing: border-box; }
    body {
      margin: 0;
      min-height: 100vh;
      display: grid;
      place-items: center;
      background:
        radial-gradient(circle at top, rgba(240, 197, 138, 0.12), transparent 34%),
        linear-gradient(180deg, #1b150f 0%, var(--bg) 100%);
      color: var(--ink);
      font-family: Georgia, "Times New Roman", serif;
    }
    main {
      width: min(1100px, 92vw);
      display: grid;
      gap: 22px;
      text-align: center;
    }
    .label {
      color: var(--muted);
      letter-spacing: 0.22em;
      text-transform: uppercase;
      font-size: 0.86rem;
    }
    .line {
      font-size: clamp(2rem, 5.6vw, 4.8rem);
      line-height: 1.18;
      font-weight: 700;
      text-wrap: balance;
    }
    .history {
      display: grid;
      gap: 12px;
      color: var(--muted);
      font-size: clamp(1rem, 2vw, 1.6rem);
    }
  </style>
</head>
<body>
  <main>
    <div class="label">Live Translation</div>
    <div class="line" id="current-line">Waiting for the sermon to begin…</div>
    <div class="history" id="history"></div>
  </main>
  <script>
    async function refresh() {
      const response = await fetch('/api/status');
      const status = await response.json();
      const lines = status.projection_lines || [];
      document.getElementById('current-line').textContent = lines.length ? lines[lines.length - 1] : 'Waiting for the sermon to begin…';
      document.getElementById('history').innerHTML = lines.slice(0, -1).reverse().map((line) => `<div>${line}</div>`).join('');
    }
    refresh();
    setInterval(refresh, 1200);
  </script>
</body>
</html>
  )HTML";
}

}  // namespace lst::web_assets
