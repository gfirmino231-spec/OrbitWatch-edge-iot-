# 🛰️ OrbitWatch — Edge Computing & Computer Systems

**FIAP · Global Solution 2026 · Indústria Espacial: O Código que Move o Universo**
**Disciplina:** Edge Computing & Computer Systems

---

## 👤 Integrante

| Nome | RM | Turma |
|------|----|-------|
| Gustavo Firmino Barbosa | 566903 | ESP1 |

---

## 📋 Descrição da Solução

O **OrbitWatch Edge Node** é o componente embarcado da plataforma OrbitWatch — sistema de alerta precoce para queimadas e enchentes via dados orbitais. O nó de campo realiza **monitoramento local em tempo real** de parâmetros físicos do ambiente, transmitindo dados ao servidor central via **protocolo MQTT**.

O ESP32 atua como um **nó sensor autônomo** que:
1. Coleta temperatura/umidade (DHT22), fumaça/gás (MQ-2/potenciômetro) e precipitação (potenciômetro)
2. Calcula um **score de risco local** (0–100) com base em três limiares
3. Publica os dados a cada 10 segundos via MQTT no broker HiveMQ
4. Recebe alertas do backend e aciona LED vermelho + buzzer localmente
5. Exibe status em tempo real no display OLED 128×64

---

## 🔩 Hardware — Componentes

| Componente | Modelo | Pino ESP32 | Função |
|---|---|---|---|
| Microcontrolador | ESP32 DevKit C V4 | — | CPU + WiFi |
| Sensor Temp/Umidade | DHT22 | GPIO 4 | Parâmetro 1: temperatura e umidade |
| Sensor Fumaça/Gás | Potenciômetro (simula MQ-2) | GPIO 34 (ADC) | Parâmetro 2: fumaça/gás |
| Sensor de Chuva | Potenciômetro (simula chuva) | GPIO 35 (ADC) | Parâmetro 3: precipitação |
| Display OLED | SSD1306 128×64 | I²C (SDA=21, SCL=22) | Leituras e alertas |
| LED Verde | 5mm | GPIO 25 | Status normal |
| LED Vermelho | 5mm | GPIO 26 | Alerta ativo |
| Buzzer | Piezoelétrico | GPIO 27 | Alarme sonoro |
| Resistores | 1kΩ × 2 | — | Limitadores de corrente |

---

## 🖼️ Imagens da Solução

### Arquitetura do Sistema
![Arquitetura](docs/images/01_arquitetura_sistema.png)

### Esquema de Circuito
![Circuito](docs/images/02_esquema_circuito.png)

### Telemetria Simulada
![Telemetria](docs/images/03_telemetria_simulada.png)

### Fluxo MQTT
![MQTT](docs/images/04_fluxo_mqtt.png)

---

## 📡 Arquitetura

```
APIs Orbitais (NASA, ESA, INPE)
         ↓
Backend OrbitWatch (Python/FastAPI)
         ↓
  MQTT broker.hivemq.com:1883
         ↓
    ESP32 Edge Node
  ┌──────────────────┐
  │ DHT22 · MQ-2     │
  │ Sensor Chuva     │
  │ Risk Engine      │
  │ OLED · LED · Buz │
  └──────────────────┘
```

---

## 📊 Parâmetros de Telemetria

### Parâmetro 1 — Temperatura (DHT22 · GPIO 4)
Limiar: **> 45°C** → +40 pontos no score de risco

### Parâmetro 2 — Fumaça/Gás (MQ-2 simulado · GPIO 34)
Limiar: **ADC > 2500** → +40 pontos no score de risco

### Parâmetro 3 — Precipitação (sensor chuva simulado · GPIO 35)
Limiar: **ADC < 500** → +20 pontos no score de risco

### Score de Risco
```
score  0–29  → NORMAL      → LED Verde
score 30–59  → RISCO_MEDIO → apenas OLED
score 60–100 → RISCO_ALTO  → LED Vermelho + Buzzer
```

---

## 📨 Tópicos MQTT

| Tópico | Direção | Descrição |
|---|---|---|
| `orbitwatch/sensor/001/data` | ESP32 → Broker | Leituras dos sensores a cada 10s |
| `orbitwatch/alert/001` | Broker → ESP32 | Alertas do backend central |

### Payload publicado pelo ESP32
```json
{
  "node_id": "orbitwatch_node_001",
  "temp_c": 48.3,
  "humidity": 22.1,
  "smoke_adc": 2870,
  "rain_adc": 310,
  "risk_score": 100,
  "status": "RISCO_ALTO"
}
```

---

## 🚀 Como Executar no Wokwi

1. Acesse [wokwi.com](https://wokwi.com) e crie um projeto **ESP32**
2. Cole o conteúdo de `firmware/orbitwatch_esp32.ino` no editor
3. Cole o conteúdo de `diagram.json` na aba do circuito
4. Adicione as bibliotecas de `libraries.txt`
5. Clique em **▶ Start Simulation**

> 🔗 **Link do Wokwi:** (https://wokwi.com/projects/465285178569468929)

### Como testar os alertas

| Ação | Efeito |
|---|---|
| Girar pot1 (MQ-2) > 75% | smoke_adc > 2500 → +40 pts |
| DHT22 temp > 45°C | +40 pts |
| Girar pot2 (chuva) < 15% | rain_adc < 500 → +20 pts |
| Todos ativados | risk_score = 100 → LED vermelho + buzzer |

---

## 📁 Estrutura do Repositório

```
orbitwatch-edge/
├── firmware/
│   └── orbitwatch_esp32.ino
├── docs/images/
│   ├── 01_arquitetura_sistema.png
│   ├── 02_esquema_circuito.png
│   ├── 03_telemetria_simulada.png
│   └── 04_fluxo_mqtt.png
├── diagram.json
├── libraries.txt
└── README.md
```

---

## 📦 Bibliotecas

| Biblioteca | Finalidade |
|---|---|
| DHT sensor library | Leitura DHT22 |
| Adafruit GFX Library | Base displays |
| Adafruit SSD1306 | Driver OLED |
| PubSubClient | Cliente MQTT |
| ArduinoJson | JSON serial/deserial |

---

*© 2026 OrbitWatch · FIAP · Engenharia de Software 1º Ano · Gustavo Firmino Barbosa · RM 566903*
