"use client";

import { useSettings } from "@/lib/settings-context";
import { BatteryIndicator } from "@/components/battery-indicator";

export function HeaderBattery() {
  const { settings } = useSettings();

  if (!settings.batteryIndicator) return null;

  return <BatteryIndicator />;
}
