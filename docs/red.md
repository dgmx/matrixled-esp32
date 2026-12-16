# Red: DHCP, mDNS, IP fija y HTTP

## 1. Direccionamiento actual

Al arrancar, el ESP32 pide IP por DHCP a la red indicada en `WIFI_SSID` (`config.h`). Durante las pruebas se usó una red real; el repositorio solo guarda el placeholder `TU_SSID`. El monitor serie muestra algo como:

```text
WiFi connected
mDNS listo: http://matriz.local
Server started
08:3A:F2:7C:07:D8
Assigned IP
192.168.1.138
```

| Dato | Valor de ejemplo | Uso |
|---|---|---|
| IP | 192.168.1.138 | Acceso directo `http://192.168.1.138/` |
| MAC | 08:3A:F2:7C:07:D8 | Reserva DHCP en el router |
| Puerto | 80 | HTTP |
| Nombre mDNS | `matriz.local` | Acceso por nombre |

El servidor escucha en el puerto 80, por eso no hace falta escribir `:80` en la URL.

---

## 2. mDNS (Multicast DNS)

### Qué hace

`MDNS.begin(MDNS_NAME)` hace que el ESP32 responda en la red local al nombre **`matriz.local`** (valor por defecto de `MDNS_NAME` en `config.h`). `MDNS.addService("http", "tcp", 80)` además anuncia que ofrece un servicio web en el puerto 80 (lo que sistemas tipo Bonjour/Avahi pueden descubrir).

```cpp
if (MDNS.begin(MDNS_NAME))
{
  MDNS.addService("http", "tcp", 80);
  Serial.print("mDNS listo: http://");
  Serial.print(MDNS_NAME);
  Serial.println(".local");
}
```

### Ventajas

- No hay que recordar la IP.
- Si el router le da otra IP, el enlace `http://matriz.local/` sigue funcionando.
- No requiere configurar el router.

### Limitaciones

- Solo dentro de la **misma red/VLAN**. No funciona desde internet ni desde otra subnet sin repetidor mDNS.
- Chrome en Android lo resuelve bien; macOS/iOS muy bien (Bonjour). Algunas apps nativas no soportan `.local`.
- En Linux hace falta Avahi (en este equipo estaba activo: `hosts: files mdns4_minimal [NOTFOUND=return] dns`).

### Comprobación

```bash
getent hosts matriz.local
# 192.168.1.138   matriz.local

curl -I http://matriz.local/
# HTTP/1.1 200 OK
```

### Cambiar el nombre

Edita `MDNS_NAME` en `config.h`:

```cpp
#define MDNS_NAME "panel-led"   // http://panel-led.local
```

No hace falta tocar el `.ino`. Recuerda actualizar también el README si lo documentas.

---

## 3. Reserva DHCP por MAC (recomendado)

Es la mejor forma de «IP fija»: el ESP32 sigue usando DHCP, pero el router siempre le asigna la misma IP.

1. Entra en la configuración del router.
2. Busca **DHCP → Reservas / Static Leases**.
3. Añade la MAC `08:3A:F2:7C:07:D8` (la tuya saldrá por serie) y asígnale `192.168.1.138`.
4. Guarda y reinicia el ESP32.

Ventajas sobre la IP fija en código: no hay que regrabar el firmware si cambias de red, y evitas duplicados con otros dispositivos.

---

## 4. IP estática en el código

Si prefieres fijarla en el firmware, añade **antes** de `WiFi.begin(...)`:

```cpp
IPAddress ip(192, 168, 1, 50);
IPAddress gateway(192, 168, 1, 1);
IPAddress subnet(255, 255, 255, 0);
IPAddress dns(8, 8, 8, 8);

WiFi.config(ip, gateway, subnet, dns);
WiFi.begin(ssid, password);
```

| Parámetro | Qué es | Valor típico |
|---|---|---|
| `ip` | IP que quieres para el ESP32 | `192.168.1.50` |
| `gateway` | Router | `192.168.1.1` |
| `subnet` | Máscara de red | `255.255.255.0` |
| `dns` | Servidor DNS (opcional aquí; no se usa para nada en el sketch) | `8.8.8.8` o el router |

**Precaución:** elige una IP fuera del rango DHCP del router (por ejemplo, si DHCP reparte del .100 al .200, usa el .50). Si no, dos dispositivos podrían recibir la misma IP y la red fallará. Comprueba también que tu red sea realmente `192.168.1.x`: mira la IP de tu ordenador.

---

## 5. Protocolo HTTP usado

### Petición que envía el JS

```text
GET /&MSG=%C3%A1%20%C3%A9/&SD=L/&I=0/&SP=40/&nocache=123456 HTTP/1.1
```

Los separadores son `/&` en vez del típico `?` y `&`. El ESP32 busca literalmente `strstr(szMesg, "/&MSG=")`, por lo que el formato es parte del contrato entre el HTML y el firmware. Cambiarlo obliga a cambiar ambos.

| Clave | Valor | Significado |
|---|---|---|
| `MSG` | texto codificado | Mensaje a mostrar |
| `SD` | `L` / `R` | Dirección del scroll |
| `I` | `0` / `1` | Normal / inversa |
| `SP` | 10–200 | Ms por frame (mayor = más lento) |
| `nocache` | aleatorio | Evita caché del navegador |

### Respuesta

```text
HTTP/1.1 200 OK
Content-Type: text/html; charset=utf-8
Cache-Control: no-store
Connection: close

<!DOCTYPE html>...
```

El servidor es **muy simple**: atiende una conexión cada vez, con un timeout de 2 segundos, y cierra con `client.stop()`. Suficiente para unos pocos dispositivos en casa o en el aula.

---

## 6. WiFi 2.4 GHz

El ESP32 original (ESP32-WROOM-32) **no soporta 5 GHz**. Si tu router es dual-band, asegúrate de conectarte al SSID de 2.4 GHz. Si el monitor serie muestra repetidamente:

```text
NO_SSID_AVAIL
CONNECT_FAILED
IDLE
```

comprueba banda, contraseña y distancia al router.

---

## 7. Pruebas rápidas desde el terminal

```bash
# Resolución mDNS
getent hosts matriz.local

# Página por nombre
curl -s -o /dev/null -w '%{http_code} %{size_download}\n' http://matriz.local/

# Página por IP
curl -s -o /dev/null -w '%{http_code} %{size_download}\n' http://192.168.1.138/

# Enviar un mensaje con acentos igual que el formulario
curl 'http://matriz.local/&MSG=%C3%A1%20%C3%B1/&SD=L/&I=0/&SP=40/&nocache=123'
```

---

Volver al [README](../README.md).
