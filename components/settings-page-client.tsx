"use client";

import { useState } from "react";

import { useSettings } from "@/lib/settings-context";
import { Switch } from "@/components/ui/switch";
import { Battery, Search, Keyboard, Cpu, Wifi, WifiOff } from "lucide-react";
import { Button } from "@/components/ui/button";
import { Input } from "@/components/ui/input";
import { deviceFetch } from "@/lib/device-client";

const settingsItems = [
  {
    key: "batteryIndicator" as const,
    title: "Индикатор батареи",
    description: "Показывать заряд батареи в правом верхнем углу хедера",
    icon: Battery,
  },
  {
    key: "searchBar" as const,
    title: "Строка поиска",
    description:
      "Показывать строку поиска в модальных окнах выбора из библиотеки",
    icon: Search,
  },
  {
    key: "virtualKeyboard" as const,
    title: "Экранная клавиатура",
    description: "Показывать виртуальную клавиатуру для полей ввода поиска",
    icon: Keyboard,
  },
];

export function SettingsPageClient() {
  const { settings, updateSetting } = useSettings();
  const [connectionState, setConnectionState] = useState<"idle" | "checking" | "connected" | "error">("idle");
  const [connectionMessage, setConnectionMessage] = useState("");

  async function testDeviceConnection() {
    setConnectionState("checking");
    setConnectionMessage("Проверяем доступность ESP32...");
    try {
      const response = await deviceFetch("/api/health");
      if (!response.ok) {
        throw new Error("Устройство ответило HTTP " + response.status);
      }
      const health = (await response.json()) as { status?: string; ip?: string };
      if (health.status !== "ok") {
        throw new Error("Устройство вернуло некорректный статус");
      }
      window.localStorage.setItem("deviceAccessEnabled", "true");
      setConnectionState("connected");
      setConnectionMessage("ESP32 доступен" + (health.ip ? " · " + health.ip : ""));
    } catch (error) {
      setConnectionState("error");
      setConnectionMessage(
        error instanceof Error
          ? error.message
          : "Не удалось подключиться. Проверьте Wi-Fi и разрешение локальной сети в браузере."
      );
    }
  }

  return (
    <div className="container mx-auto px-4 py-12 animate-in fade-in slide-in-from-bottom-4 duration-500">
      <div className="mx-auto max-w-lg space-y-8">
        <div className="space-y-2">
          <h1 className="text-3xl font-bold tracking-tight">Настройки</h1>
          <p className="text-muted-foreground">
            Управляйте отображением элементов интерфейса
          </p>
        </div>

        <section className="space-y-4 rounded-xl border bg-card p-5">
          <div className="flex items-center gap-3">
            <div className="flex h-10 w-10 items-center justify-center rounded-lg bg-primary/10 text-primary">
              <Cpu className="h-5 w-5" />
            </div>
            <div>
              <h2 className="font-semibold">Устройство ESP32</h2>
              <p className="text-sm text-muted-foreground">
                Адрес HTTP API платы в локальной сети
              </p>
            </div>
          </div>
          <div className="space-y-2">
            <label htmlFor="deviceBaseUrl" className="text-sm font-medium">
              Адрес устройства
            </label>
            <Input
              id="deviceBaseUrl"
              value={settings.deviceBaseUrl}
              onChange={(event) => {
                updateSetting("deviceBaseUrl", event.target.value);
                window.localStorage.removeItem("deviceAccessEnabled");
                setConnectionState("idle");
                setConnectionMessage("");
              }}
              placeholder="http://192.168.4.1"
              inputMode="url"
              autoCapitalize="none"
              spellCheck={false}
            />
            <p className="text-xs text-muted-foreground">
              По умолчанию: http://192.168.4.1 — точка доступа iButton-Emulator.
              При подключении с HTTPS браузер может запросить разрешение на доступ к локальной сети.
            </p>
          </div>
          <div className="flex flex-wrap items-center gap-3">
            <Button
              type="button"
              onClick={testDeviceConnection}
              disabled={connectionState === "checking"}
            >
              <Wifi className="mr-2 h-4 w-4" />
              {connectionState === "checking" ? "Проверка..." : "Проверить подключение"}
            </Button>
            {connectionState === "connected" && (
              <span className="inline-flex items-center gap-1.5 text-sm text-emerald-600">
                <Wifi className="h-4 w-4" />
                {connectionMessage}
              </span>
            )}
            {connectionState === "error" && (
              <span className="inline-flex items-center gap-1.5 text-sm text-destructive">
                <WifiOff className="h-4 w-4" />
                {connectionMessage}
              </span>
            )}
          </div>
        </section>

        <div className="space-y-4">
          {settingsItems.map((item) => {
            const Icon = item.icon;
            return (
              <div
                key={item.key}
                className="flex items-center justify-between rounded-xl border bg-card p-5 transition-colors hover:bg-accent/50"
              >
                <div className="flex items-start gap-4">
                  <div className="flex h-10 w-10 shrink-0 items-center justify-center rounded-lg bg-primary/10 text-primary">
                    <Icon className="h-5 w-5" />
                  </div>
                  <div className="space-y-0.5">
                    <label
                      htmlFor={item.key}
                      className="text-base font-medium cursor-pointer"
                    >
                      {item.title}
                    </label>
                    <p className="text-sm text-muted-foreground">
                      {item.description}
                    </p>
                  </div>
                </div>
                <Switch
                  id={item.key}
                  checked={settings[item.key]}
                  onCheckedChange={(checked) =>
                    updateSetting(item.key, checked)
                  }
                />
              </div>
            );
          })}
        </div>
      </div>
    </div>
  );
}
