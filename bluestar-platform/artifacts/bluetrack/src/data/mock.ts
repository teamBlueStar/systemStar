export interface Vehicle {
  id: string;
  name: string;
  plate: string;
  driver: string;
  status: 'moving' | 'stopped' | 'offline' | 'alarm';
  speed: number;
  lat: number;
  lng: number;
  address: string;
  lastSeen: string;
  battery: number;
  gpsStatus: 'good' | 'lost';
  engineOn: boolean;
  odometer: number;
  fuelLevel: number;
  clientId: string;
}

export interface Alert {
  id: string;
  vehicleName: string;
  type: 'speeding' | 'engine_on' | 'engine_off' | 'gps_lost' | 'low_battery' | 'sos' | 'geofence_in' | 'geofence_out';
  severity: 'critical' | 'warning' | 'info';
  message: string;
  timestamp: string;
  read: boolean;
}

export interface Client {
  id: string;
  name: string;
  contactEmail: string;
  plan: 'Enterprise' | 'Pro' | 'Basic';
  vehicleCount: number;
}

export interface Driver {
  id: string;
  name: string;
  license: string;
  phone: string;
  status: 'active' | 'inactive';
  vehicleId: string | null;
  totalKm: number;
  avgSpeed: number;
}

export interface Geofence {
  id: string;
  name: string;
  type: 'circle' | 'polygon';
  color: string;
  active: boolean;
  entryAlert: boolean;
  exitAlert: boolean;
  center?: [number, number];
  radius?: number;
  points?: [number, number][];
}

const now = new Date();

export const MOCK_VEHICLES: Vehicle[] = [
  {
    id: 'veh-001',
    name: 'T-01 Trailer Caja Seca',
    plate: 'ABC-123-A',
    driver: 'Carlos Mendoza',
    status: 'moving',
    speed: 72,
    lat: 19.4326,
    lng: -99.1332,
    address: 'CDMX',
    lastSeen: now.toISOString(),
    battery: 96,
    gpsStatus: 'good',
    engineOn: true,
    odometer: 128450,
    fuelLevel: 78,
    clientId: 'client-001',
  },
  {
    id: 'veh-002',
    name: 'T-02 Reparto Urbano',
    plate: 'DEF-456-B',
    driver: 'María López',
    status: 'stopped',
    speed: 0,
    lat: 19.4422,
    lng: -99.1455,
    address: 'Naucalpan',
    lastSeen: now.toISOString(),
    battery: 88,
    gpsStatus: 'good',
    engineOn: false,
    odometer: 84220,
    fuelLevel: 62,
    clientId: 'client-002',
  },
];

export const MOCK_ALERTS: Alert[] = [
  {
    id: 'alert-001',
    vehicleName: 'T-01 Trailer Caja Seca',
    type: 'speeding',
    severity: 'warning',
    message: 'Exceso de velocidad detectado',
    timestamp: now.toISOString(),
    read: false,
  },
];

export const MOCK_CLIENTS: Client[] = [
  {
    id: 'client-001',
    name: 'Logística Nacional',
    contactEmail: 'operaciones@logistica-nacional.mx',
    plan: 'Enterprise',
    vehicleCount: 24,
  },
  {
    id: 'client-002',
    name: 'Distribuciones Central',
    contactEmail: 'control@distribuciones.mx',
    plan: 'Pro',
    vehicleCount: 12,
  },
];

export const MOCK_DRIVERS: Driver[] = [
  {
    id: 'driver-001',
    name: 'Carlos Mendoza',
    license: 'LIC-7834',
    phone: '55 1234 5678',
    status: 'active',
    vehicleId: 'veh-001',
    totalKm: 128450,
    avgSpeed: 58,
  },
  {
    id: 'driver-002',
    name: 'María López',
    license: 'LIC-4521',
    phone: '55 9876 5432',
    status: 'active',
    vehicleId: 'veh-002',
    totalKm: 84220,
    avgSpeed: 42,
  },
];

export const MOCK_GEOFENCES: Geofence[] = [
  {
    id: 'geofence-001',
    name: 'Cedis Norte',
    type: 'circle',
    color: '#22c55e',
    active: true,
    entryAlert: true,
    exitAlert: true,
    center: [19.4600, -99.1800],
    radius: 900,
  },
];
