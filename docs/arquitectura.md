# Arquitectura

## Capas

1. Ingesta: sockets TCP/HTTP y framing por protocolo.
2. Protocolos: adaptadores independientes que producen un modelo común.
3. Dominio: dispositivos, vehículos, posiciones, alertas y comandos.
4. Persistencia: repositorios con alcance por `clientId`.
5. API: endpoints para las aplicaciones y clientes externos.
6. Frontends: BlueTrack para clientes y BlueStar Admin para operación.

El C++ de `systemStar` debe concentrarse en ingesta y procesamiento de alto
volumen. La autenticación de usuarios y la configuración comercial permanecen
en el API compartido hasta que exista una razón operativa para migrarlas.
## Sesiones TCP y búfer de recepción

Cada `Session` mantiene un `PacketBuffer` con capacidad máxima configurable.
Por defecto, la capacidad es de 64 KiB (65536 bytes).

- `receiveBuffered()` lee como máximo una vez del socket por llamada y agrega
  los bytes recibidos al búfer existente.
- `pendingBytes()` permite consultar los bytes acumulados sin consumirlos.
- `pendingSize()` informa cuántos bytes están pendientes.
- `consumePending(size)` consume una cantidad de bytes desde el inicio del
  búfer. Si la cantidad supera los bytes disponibles, la operación falla.
- `maxBufferedBytes()` informa la capacidad máxima configurada.
- `BufferFull` indica que no queda capacidad para leer más bytes en el búfer.
- `WouldBlock`, `Closed` y `Error` distinguen los resultados de recepción
  del socket.

La función `receive()` continúa disponible para los consumidores que gestionan
su propio framing. No debe mezclarse con `receiveBuffered()` en una misma
sesión sin controlar explícitamente qué bytes consume cada llamada.

Este búfer conserva bytes TCP; no identifica por sí mismo los límites de los
paquetes GPS. El framing, la detección de protocolo y la decodificación son
responsabilidades posteriores.
