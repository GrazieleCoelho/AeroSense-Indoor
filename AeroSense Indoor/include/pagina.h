#pragma once
#include <Arduino.h>

const char MAIN_PAGE[] PROGMEM = R"rawliteral(
<!doctype html>
<html lang="pt-BR">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>AeroSense Indoor</title>
<style>
*{box-sizing:border-box}
body{font-family:Arial,sans-serif;background:#101923;color:#eef;margin:0;padding:20px;text-align:center}
main{max-width:1000px;margin:auto}
h1{color:#40d9a0;margin:0 0 4px}
.sub{color:#8fa6bf;margin:0 0 20px;font-size:.95em}
.grid{display:grid;grid-template-columns:repeat(auto-fit,minmax(210px,1fr));gap:14px;margin-bottom:18px}
.card{background:#1b2938;padding:18px;border-radius:14px;border:2px solid #2a3d52;transition:.2s}
.card h2{margin:0 0 8px;font-size:.95em;color:#9fb4ca;text-transform:uppercase;letter-spacing:.5px}
.val{font-size:2em;font-weight:bold;margin:10px 0;overflow-wrap:anywhere}
.badge{display:inline-block;padding:5px 11px;border-radius:20px;font-size:.82em;font-weight:bold;background:#2a3d52;color:#cbd5e1}
.st-normal{border-color:#22c55e}.st-normal .badge{background:#14532d;color:#86efac}
.st-warn{border-color:#eab308}.st-warn .badge{background:#713f12;color:#fde047}
.st-alert{border-color:#ef4444;animation:pulse 1.2s infinite}.st-alert .badge{background:#7f1d1d;color:#fca5a5}
.st-pending{border-color:#64748b}.st-pending .badge{background:#334155;color:#cbd5e1}
.note{font-size:.92em;line-height:1.45;color:#cbd5e1;margin:12px 0 0;min-height:2.6em}
.panel{background:#1b2938;padding:18px;border-radius:14px;border:1px solid #2a3d52;margin-bottom:16px}
.panel h3{margin:0 0 10px;font-size:.95em;color:#9fb4ca;text-align:left}
canvas{width:100%;height:190px;display:block;background:#131e2a;border-radius:8px}
.actions{display:flex;gap:12px;justify-content:center;flex-wrap:wrap;margin-bottom:14px}
button{padding:11px 20px;border:0;border-radius:8px;background:#40d9a0;color:#0b131b;font-weight:bold;cursor:pointer;font-size:.95em}
button:hover{filter:brightness(1.1)}button:disabled{opacity:.6;cursor:wait}
button.sec{background:#2c4056;color:#eef}
.meta{font-size:.85em;color:#7e95ad;display:flex;justify-content:center;gap:18px;flex-wrap:wrap}
@keyframes pulse{0%,100%{box-shadow:0 0 0 0 rgba(239,68,68,.25)}50%{box-shadow:0 0 16px 3px rgba(239,68,68,.45)}}
</style>
</head>
<body>
<main>
<h1>AeroSense Indoor</h1>
<p class="sub">Supervisório de Instrumentação e Monitoramento Ambiental</p>

<div class="grid">
  <div class="card" id="cardTemp">
    <h2>Temperatura principal — NTC</h2>
    <div class="val"><span id="temp">--</span> °C</div>
    <span class="badge" id="tempBadge">AGUARDANDO</span>
  </div>
  <div class="card st-pending">
    <h2>Temperatura — LM35</h2>
    <div class="val">-- °C</div>
    <span class="badge">VALIDAÇÃO FUTURA</span>
  </div>
  <div class="card" id="cardCO2">
    <h2>Concentração de CO₂</h2>
    <div class="val"><span id="co2">--</span> ppm</div>
    <span class="badge" id="co2Badge">AGUARDANDO SENSOR</span>
  </div>
  <div class="card st-pending" id="cardLevel">
    <h2>Classificação do ambiente</h2>
    <div class="val" id="level">AGUARDANDO</div>
    <span class="badge" id="scenario">SEM CASO</span>
    <p class="note" id="message">Aguardando sensor de CO₂ e calibração.</p>
  </div>
</div>

<div class="panel">
  <h3>Tendência — Temperatura NTC (limites de referência: 29 °C e 32 °C)</h3>
  <canvas id="chart" width="900" height="190"></canvas>
</div>

<div class="actions">
  <button onclick="runTest()" id="btnTest">Testar LEDs / Buzzer</button>
  <button class="sec" onclick="clearChart()">Limpar Gráfico</button>
</div>

<div class="meta">
  <span>ADC NTC: <strong id="adc">--</strong></span>
  <span id="conn">Conectando...</span>
</div>
</main>

<script>
const MAX_PTS=60;
const TEMP_MIN=10,TEMP_MAX=45;
const hist=[];

function drawChart(){
  const c=document.getElementById('chart'),ctx=c.getContext('2d');
  const w=c.width,h=c.height,pad=30;
  ctx.clearRect(0,0,w,h);
  const mapY=v=>h-pad-((Math.max(TEMP_MIN,Math.min(TEMP_MAX,v))-TEMP_MIN)/(TEMP_MAX-TEMP_MIN))*(h-2*pad);

  ctx.strokeStyle='#223244';ctx.fillStyle='#8fa6bf';ctx.font='12px Arial';
  for(let t=10;t<=40;t+=10){
    const y=mapY(t);ctx.beginPath();ctx.moveTo(pad,y);ctx.lineTo(w-10,y);ctx.stroke();ctx.fillText(t+'°',5,y+4);
  }

  [29,32].forEach((limite)=>{
    const y=mapY(limite);ctx.strokeStyle='#eab308';ctx.setLineDash([6,4]);
    ctx.beginPath();ctx.moveTo(pad,y);ctx.lineTo(w-10,y);ctx.stroke();
    ctx.setLineDash([]);ctx.fillStyle='#fde047';ctx.fillText(limite+'°C',w-55,y-5);
  });

  if(hist.length<2)return;
  ctx.strokeStyle='#40d9a0';ctx.lineWidth=2.5;ctx.beginPath();
  hist.forEach((v,i)=>{
    const x=pad+(i/(MAX_PTS-1))*(w-pad-10),y=mapY(v);
    i?ctx.lineTo(x,y):ctx.moveTo(x,y);
  });
  ctx.stroke();ctx.lineWidth=1;
}

function clearChart(){hist.length=0;drawChart();}

async function runTest(){
  const b=document.getElementById('btnTest');
  b.disabled=true;b.textContent='Executando teste...';
  try{await fetch('/test');}catch(e){}
  setTimeout(()=>{b.disabled=false;b.textContent='Testar LEDs / Buzzer';},1500);
}

function updateLevelCard(level){
  const card=document.getElementById('cardLevel');
  card.className='card';
  if(level==='VERDE')card.classList.add('st-normal');
  else if(level==='AMARELO')card.classList.add('st-warn');
  else if(level==='VERMELHO')card.classList.add('st-alert');
  else card.classList.add('st-pending');
}

async function refresh(){
  try{
    const r=await fetch('/data');if(!r.ok)throw new Error('HTTP');
    const d=await r.json();

    document.getElementById('temp').textContent=d.temperature_valid?Number(d.temperature).toFixed(1):'--';
    document.getElementById('adc').textContent=d.ntc_adc;
    document.getElementById('tempBadge').textContent=d.temperature_valid?'NTC ATIVO':'LEITURA INVÁLIDA';

    document.getElementById('co2').textContent=d.co2_valid?Number(d.co2_ppm).toFixed(0):'--';
    document.getElementById('co2Badge').textContent=d.co2_valid?'LEITURA DISPONÍVEL':'AGUARDANDO SENSOR / CALIBRAÇÃO';

    document.getElementById('level').textContent=d.level;
    document.getElementById('scenario').textContent=d.scenario>0?('CASO '+d.scenario):'CASO NÃO DETERMINADO';
    document.getElementById('message').textContent=d.message;
    document.getElementById('conn').textContent='ESP32 conectado';

    updateLevelCard(d.level);
    if(d.temperature_valid){
      hist.push(Number(d.temperature));
      if(hist.length>MAX_PTS)hist.shift();
      drawChart();
    }
  }catch(e){
    document.getElementById('conn').textContent='Falha de comunicação';
  }
}

drawChart();refresh();setInterval(refresh,1000);
</script>
</body>
</html>
)rawliteral";
