import React, { createContext, useContext, useState, useEffect } from 'react';
import { MOCK_ALERTS, Vehicle, Alert } from '../data/mock';
import { useAuthContext } from '@/contexts/AuthContext';

interface AppContextType {
  vehicles: Vehicle[];
  alerts: Alert[];
  markAsRead: (id: string) => void;
  markAllAsRead: () => void;
}

const AppContext = createContext<AppContextType | null>(null);

export function AppProvider({ children }: { children: React.ReactNode }) {
  const { isAuthenticated } = useAuthContext();
  const [vehicles, setVehicles] = useState<Vehicle[]>([]);
  const [alerts, setAlerts] = useState<Alert[]>(MOCK_ALERTS);

  useEffect(() => {
    if (!isAuthenticated) {
      setVehicles([]);
      return;
    }

    let cancelled = false;
    let requestPending = false;
    const refreshVehicles = async () => {
      if (requestPending) return;
      requestPending = true;
      try {
        const response = await fetch('/api/fleet/vehicles', { credentials: 'include' });
        if (!response.ok) {
          throw new Error(`No se pudieron cargar vehículos (${response.status})`);
        }
        const rows: Array<Record<string, unknown>> = await response.json();
        if (cancelled) return;
        setVehicles(rows.map((row) => ({
          id: String(row.id),
          name: String(row.name || 'Vehículo'),
          plate: String(row.plate || ''),
          driver: String(row.driver || 'Sin asignar'),
          status: (row.status || 'offline') as Vehicle['status'],
          speed: Number(row.speed || 0),
          lat: Number(row.lat || 19.4326),
          lng: Number(row.lng || -99.1332),
          address: String(row.address || 'Sin ubicación'),
          lastSeen: String(row.lastSeen || new Date().toISOString()),
          battery: 100,
          gpsStatus: row.status === 'offline' ? 'lost' : 'good',
          engineOn: row.status === 'moving',
          odometer: 0,
          fuelLevel: 0,
          clientId: String(row.clientId || ''),
        })));
      } catch (error) {
        if (!cancelled) {
          console.error('Error al actualizar ubicaciones de vehículos:', error);
        }
      } finally {
        requestPending = false;
      }
    };

    void refreshVehicles();
    const interval = setInterval(() => void refreshVehicles(), 5000);
    return () => {
      cancelled = true;
      clearInterval(interval);
    };
  }, [isAuthenticated]);

  const markAsRead = (id: string) => {
    setAlerts(prev => prev.map(a => a.id === id ? { ...a, read: true } : a));
  };

  const markAllAsRead = () => {
    setAlerts(prev => prev.map(a => ({ ...a, read: true })));
  };

  return React.createElement(AppContext.Provider, {
    value: { vehicles, alerts, markAsRead, markAllAsRead }
  }, children);
}

export function useAppStore() {
  const context = useContext(AppContext);
  if (!context) throw new Error('useAppStore must be used within AppProvider');
  return context;
}
