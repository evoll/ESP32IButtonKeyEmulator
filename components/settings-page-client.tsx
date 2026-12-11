"use client";

import { useSettings } from "@/lib/settings-context";
import { Switch } from "@/components/ui/switch";
import { Battery, Search, Keyboard } from "lucide-react";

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

  return (
    <div className="container mx-auto px-4 py-12 animate-in fade-in slide-in-from-bottom-4 duration-500">
      <div className="mx-auto max-w-lg space-y-8">
        <div className="space-y-2">
          <h1 className="text-3xl font-bold tracking-tight">Настройки</h1>
          <p className="text-muted-foreground">
            Управляйте отображением элементов интерфейса
          </p>
        </div>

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
