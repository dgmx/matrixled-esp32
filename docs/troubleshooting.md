# Solución de problemas

| Síntoma | Causa probable | Solución |
|---|---|---|
| La matriz no enciende nada | Falta masa común o alimentación | Une GND de ESP32 + fuente + módulos. Alimenta los módulos con 5 V externos (≥ 2 A) y el ESP32 por USB |
| Se ven caracteres aleatorios o parpadeo | Nivel lógico 3.3 V → 5 V al límite, o cables largos | Añade convertidor de nivel en `DIN`, `CLK` y `CS`; baja `P.setIntensity()` |
| Aparece `Ã¡` en vez de `á` | El decodificador trata cada `%XX` por separado | Usa el `getData()` de este repo: decodifica UTF-8 → Latin-1 |
| El mensaje inicial sale `ComputaciÃ³n` | Se escribió en UTF-8 directo en `strcpy` | Usa escapes octales: `"Computaci\363n y Rob\363tica"` |
| Emojis o caracteres no latinos salen como `?` | La fuente de MD_MAX72XX solo cubre Latin-1 | Es normal; usa una fuente personalizada o equivalente ASCII |
| La web sale con acentos raros | Falta `charset` | Comprueba `<meta charset="UTF-8">` y la cabecera `Content-Type` |
| `NO_SSID_AVAIL` en serie | SSID de 5 GHz o fuera de alcance | Usa red 2.4 GHz, acércate al router |
| `CONNECT_FAILED` | Contraseña incorrecta | Revisa `WIFI_PASSWORD` en `config.h` (mayúsculas y caracteres especiales) |
| Compila pero conecta a `TU_SSID` | Falta `config.h` | Copia `config.h.example` a `config.h` y rellena los tres valores |
| Se conecta pero no hay web | Servidor no arrancado o IP equivocada | Mira `Assigned IP` en serie y comprueba `curl http://IP/` |
| `matriz.local` no resuelve | mDNS no arrancó o equipo en otra VLAN | Revisa `mDNS listo:` en serie; usa la IP; comprueba Avahi/Bonjour en el cliente |
| El puerto serie está ocupado al subir | Monitor serie del IDE abierto | Ciérralo antes de subir; el IDE lo puede reabrir después |
| El texto va al revés o empieza en el módulo 4 | Orden de cascade o `HARDWARE_TYPE` incorrecto | Conecta `DIN` del ESP32 al módulo izquierdo; prueba `PAROLA_HW` / `GENERIC_HW` |
| El texto se corta al enviar mensajes muy largos | Buffer de petición pequeño | Ya ampliado a 2048 bytes; reduce `maxlength` si sigue pasando |
| Cambias la velocidad y no se nota hasta el siguiente ciclo | `displayAnimate()` solo aplica cambios al terminar | Espera a que acabe el scroll; se llama a `displayReset()` |
| El navegador muestra una web antigua | Caché | Ya se envía `Cache-Control: no-store`; recarga con Ctrl+F5 |
| Compilación falla en `R"HTML(` | Compilador muy antiguo o edición del delimitador | Usa GCC/Arduino moderno; asegúrate de cerrar con `)HTML";` |

---

## Cómo depurar paso a paso

1. **Sin WiFi primero.** Sube [el ejemplo sin HTTP](../examples/matriz8x32_esp32_no_http/README.md). Si ahí no se ven las frases, el problema es cableado/alimentación.
2. **Monitor serie a 115200.** Debe aparecer `WiFi connected`, `mDNS listo`, MAC e IP.
3. **Prueba HTTP con `curl`.** Primero por IP, luego por `matriz.local`.
4. **Prueba del formulario.** Envía `hola` (sin acentos) y comprueba `New Msg: hola` en serie.
5. **Prueba de acentos.** Envía `á é í ó ú ñ` y comprueba la salida por serie (los bytes son Latin-1).
6. **Ajusta intensidad/velocidad** solo al final.

---

Volver al [README](../README.md).
