"use client";

import { useEffect, useState } from "react";
import { Battery, BatteryWarning, X } from "lucide-react";
import { Skeleton } from "@/components/ui/skeleton";
import { deviceFetch } from "@/lib/device-client";

interface BatteryData {
  percentage?: number;
  isConnected: boolean;
  isCharging?: boolean;
  timestamp: string;
}

export function BatteryIndicator() {
  const [data, setData] = useState<BatteryData | null>(null);
  const [error, setError] = useState(false);

  useEffect(() => {
    async function fetchBattery() {
      try {
        if (window.localStorage.getItem("deviceAccessEnabled") !== "true") {
          setData({ isConnected: false, timestamp: new Date().toISOString() });
          setError(false);
          return;
        }

        const res = await deviceFetch("/api/battery");
        if (!res.ok) throw new Error("Failed to fetch");
        const json = (await res.json()) as { percentage?: number };
        setData({
          percentage: json.percentage,
          isConnected: typeof json.percentage === "number",
          isCharging: false,
          timestamp: new Date().toISOString(),
        });
        setError(false);
      } catch {
        setError(true);
      }
    }

    fetchBattery();
    const interval = setInterval(fetchBattery, 10_000);
    return () => clearInterval(interval);
  }, []);

  if (error) {
    return (
      <div className="flex items-center gap-1.5 text-xs text-muted-foreground">
        <X className="h-4 w-4" />
        <span>Ошибка</span>
      </div>
    );
  }

  if (!data) {
    return <Skeleton className="h-5 w-16" />;
  }

  if (!data.isConnected || data.percentage == null) {
    return (
      <div className="flex items-center gap-1.5 text-xs text-muted-foreground/60">
        <span className="relative inline-flex items-center justify-center">
          <Battery className="h-4 w-4" />
          <span className="absolute inset-0 flex items-center justify-center pointer-events-none">
            <span className="h-4 w-0.5 bg-destructive rotate-45 absolute" />
          </span>
        </span>
      </div>
    );
  }

  const percentage = data.percentage;
  const colorClass =
    percentage <= 15
      ? "text-destructive"
      : percentage <= 30
        ? "text-amber-500"
        : "text-muted-foreground";

  return (
    <div className={`flex items-center gap-1.5 text-xs ${colorClass}`}>
      {percentage <= 10 ? (
        <BatteryWarning className="h-4 w-4" />
      ) : (
        <Battery className="h-4 w-4" />
      )}
      <span className="tabular-nums">{percentage}%</span>
    </div>
  );
}
