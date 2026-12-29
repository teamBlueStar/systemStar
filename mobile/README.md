# Mobile

El cliente Android enviará ubicaciones directamente a SystemStar. El servidor
de desarrollo expone este contrato:

```http
POST /api/v1/mobile/positions
Authorization: Bearer <SYSTEMSTAR_MOBILE_TOKEN>
Content-Type: application/json
```

```json
{
  "deviceId": "42",
  "latitude": 19.4326,
  "longitude": -99.1332,
  "accuracyMeters": 8.0,
  "recordedAtMs": 1760000000000,
  "speedMetersPerSecond": 2.4,
  "headingDegrees": 120.0
}
```

Los campos de velocidad y rumbo son opcionales. SystemStar responde `201` al
guardar. `GET /api/v1/positions/latest` devuelve la posición más reciente por
dispositivo y requiere `SYSTEMSTAR_DASHBOARD_TOKEN`; el envío usa
`SYSTEMSTAR_MOBILE_TOKEN`.

Para que BlueTrack relacione la ubicación con un vehículo, `deviceId` debe ser
el ID del dispositivo asignado a ese vehículo en BlueTrack, enviado como texto.
El API de BlueTrack consulta SystemStar en el servidor y superpone la posición
al vehículo; configura allí `SYSTEMSTAR_API_URL` y `SYSTEMSTAR_DASHBOARD_TOKEN`.

La app debe solicitar permiso explícito de ubicación y no enviar datos si el
usuario desactiva el seguimiento. El token compartido es solo para desarrollo;
antes de producción se reemplazará por credenciales individuales por
dispositivo y transporte HTTPS. El seguimiento confiable en segundo plano
requiere integrar los permisos y servicios nativos de Android.