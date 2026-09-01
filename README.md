# 📡 WiFi Gratis — Portal de Concientización sobre Redes Abiertas

Proyecto educativo basado en **NodeMCU ESP8266** que simula un punto de acceso WiFi abierto (`WiFi Gratis`) con un **portal cautivo** que, al conectarse, muestra un mensaje de concientización sobre los riesgos de usar redes públicas sin protección. Incluye una pantalla **OLED SSD1306** que muestra en tiempo real la cantidad de dispositivos conectados.

> Este proyecto **no captura contraseñas, credenciales ni tráfico de red**. Su único propósito es demostrar, de forma visual e inofensiva, qué tan fácil es que un dispositivo se conecte automáticamente a una red abierta sin verificar su origen.

---

## ⚠️ Uso ético y legal

Este proyecto se entrega con fines **educativos y de concientización en ciberseguridad** (charlas, talleres, ferias de tecnología, demostraciones en aula).

- No se recopila, almacena ni transmite ninguna credencial o dato personal de los dispositivos que se conectan.
- Solo se registra la dirección MAC de los dispositivos para contar conexiones únicas, dato que se descarta al reiniciar el equipo (no se persiste en almacenamiento).
- Antes de desplegarlo en un espacio público, **contá con la autorización correspondiente** del lugar o evento donde lo uses. Crear un AP con SSID similar a una red legítima o desplegarlo sin consentimiento puede constituir una infracción legal según la jurisdicción.
- Usalo únicamente en entornos controlados o autorizados (talleres, charlas, laboratorios).

---

## 🧰 Hardware requerido

| Componente | Detalle |
|---|---|
| Microcontrolador | NodeMCU ESP8266 (ESP-12E) |
| Pantalla | OLED SSD1306, 128x64 px, interfaz I2C |
| Alimentación | USB 5V (o batería con regulador a 3.3V/5V según el módulo) |
| Cables | Jumpers macho-macho |

---

## 🔌 Esquema de conexión

| OLED SSD1306 | NodeMCU ESP8266 | Función |
|---|---|---|
| VCC | 3V3 | Alimentación |
| GND | GND | Tierra |
| SDA | D2 (GPIO4) | Datos I2C |
| SCL | D1 (GPIO5) | Reloj I2C |

Esto coincide con la inicialización del bus I2C en el código: `Wire.begin(4, 5);`

<img width="1536" height="1024" alt="ChatGPT Image Aug 12, 2026, 08_34_12 AM" src="https://github.com/user-attachments/assets/51ec9d49-901d-4f56-86f2-80bd862c5c46" />

![Esquemático de conexión](./esquematico.svg)

---

## 📚 Librerías necesarias (Arduino IDE / PlatformIO)

Instalar desde el Gestor de Librerías de Arduino IDE:

- `ESP8266WiFi` (incluida en el core ESP8266)
- `ESP8266WebServer` (incluida en el core ESP8266)
- `DNSServer` (incluida en el core ESP8266)
- `Wire` (incluida por defecto)
- `Adafruit GFX Library`
- `Adafruit SSD1306`

### Configuración de la placa

1. Instalar el soporte de placas **ESP8266** en Arduino IDE (`Archivo > Preferencias > URLs Adicionales de Gestor de Tarjetas`):
   ```
   http://arduino.esp8266.com/stable/package_esp8266com_index.json
   ```
2. Seleccionar la placa: `NodeMCU 1.0 (ESP-12E Module)`.
3. Velocidad de subida sugerida: `115200`.

---

## 🚀 Instalación / Flasheo

1. Cloná este repositorio.
2. Abrí el `.ino` en Arduino IDE.
3. Instalá las librerías listadas arriba.
4. Conectá el NodeMCU por USB, seleccioná el puerto correspondiente.
5. Compilá y subí el sketch.
6. Abrí el Monitor Serial a `115200` baudios para ver el log de conexiones.

---

## ⚙️ Cómo funciona

### 1. Punto de acceso abierto
Al iniciar, el ESP8266 crea una red WiFi **abierta** (sin contraseña) con el SSID configurado en `AP_SSID` (`WiFi Gratis`), en la IP `192.168.4.1`.

### 2. Portal cautivo multiplataforma
El dispositivo levanta un servidor DNS (`DNSServer`) que responde todas las consultas apuntando al propio ESP8266, y un servidor web (`ESP8266WebServer`) que intercepta las URLs de verificación de conectividad que usan los distintos sistemas operativos para detectar portales cautivos:

| Sistema | Ruta interceptada |
|---|---|
| Android | `/generate_204`, `/gen_204` |
| iOS / macOS | `/hotspot-detect.html`, `/library/test/success.html` |
| Windows | `/connecttest.txt`, `/ncsi.txt`, `/redirect` |
| Cualquier otra petición | `onNotFound` → página principal |

Esto hace que, apenas un dispositivo se conecta, el sistema operativo abra automáticamente (o sugiera abrir) la página de concientización.

### 3. Conteo de dispositivos
Cada segundo (`INTERVALO_CHEQUEO`), el firmware consulta `wifi_softap_get_station_info()` para obtener la lista de estaciones conectadas al AP y compara las MAC contra la lista del chequeo anterior:

- **Conexiones únicas**: cantidad de MAC distintas vistas desde el arranque.
- **Ahora**: dispositivos conectados en este momento (`WiFi.softAPgetStationNum()`).

Los eventos de nuevas conexiones se registran también por Monitor Serial con marca de tiempo.

### 4. Pantalla OLED
Muestra en vivo:
```
WiFi Educativo
---------------------
Unicos: N
Ahora: M
```

### 5. Página de concientización
Al abrir cualquier navegador tras conectarse, se muestra una página con estilo oscuro explicando el riesgo de redes abiertas, aclarando que es una demostración inofensiva.

---

## 🎛️ Personalización

| Qué cambiar | Dónde |
|---|---|
| Nombre de la red | Constante `AP_SSID` |
| IP del portal | Constante `AP_IP` |
| Texto de la página | Función `manejarPaginaPrincipal()` |
| Intervalo de chequeo de clientes | Constante `INTERVALO_CHEQUEO` |
| Cantidad máxima de clientes trackeados | Constante `MAX_CLIENTES` |
| Pines I2C del OLED | Llamada `Wire.begin(SDA, SCL)` en `setup()` |

---

## 📁 Estructura del proyecto

```
.
├── wifi_concientizacion.ino   # Código principal
├── esquematico.svg            # Diagrama de conexión NodeMCU–OLED
└── README.md                  # Este archivo
```

---

## 🗺️ Roadmap / posibles mejoras

- [ ] Botón físico para reiniciar contadores sin reflashear.
- [ ] Guardar estadísticas en `LittleFS` para persistir entre reinicios.
- [ ] Página con estadísticas accesible vía `/stats`.
- [ ] Selector de idioma en la página del portal.
- [ ] Modo "temporizado": el AP se apaga automáticamente tras X minutos.

---

## 📄 Licencia

`MIT License` 
---

## 🙌 Créditos

Desarrollado como herramienta de concientización en seguridad de redes WiFi.
### ☕ Si deseas ayudarme a seguir creando apoyame : 
https://ko-fi.com/rocurun
