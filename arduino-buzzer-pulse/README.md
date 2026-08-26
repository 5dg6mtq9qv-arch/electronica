# Arduino Buzzer Pulse

Proyecto Arduino UNO con:

- Pulsador con resistencia pullup interna.
- Buzzer activo.
- Salida logica de pulso para conectar luego a un ESP32.

## Pines

- `D2`: pulsador a `GND`
- `D8`: buzzer activo
- `D7`: salida logica de pulso
- `GND`: tierra comun

## Funcionamiento

El pulsador usa `INPUT_PULLUP`, por eso:

- Suelto: `HIGH`
- Presionado: `LOW`

Cuando se presiona:

- El buzzer activo se enciende en `D8`.
- `D7` genera un pulso `HIGH` de 300 ms.

Cuando se suelta:

- El buzzer se apaga.

## Compilar

Desde esta carpeta:

```bash
workon electronica
pio run
```

Desde la raiz del repo:

```bash
platformio run -d arduino-buzzer-pulse
```

## Subir

```bash
workon electronica
pio run -t upload
```
