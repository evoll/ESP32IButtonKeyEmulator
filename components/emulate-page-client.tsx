"use client";

import { useState, useCallback, useMemo } from "react";
import {
  ArrowLeft,
  Fingerprint,
  Cpu,
  Zap,
  Wifi,
  Square,
  RefreshCw,
  Library,
  Search,
  Radio,
} from "lucide-react";
import { Button } from "@/components/ui/button";
import { Card, CardContent, CardHeader, CardTitle } from "@/components/ui/card";
import { Badge } from "@/components/ui/badge";
import { Input } from "@/components/ui/input";
import { toast } from "sonner";
import {
  Dialog,
  DialogContent,
  DialogHeader,
  DialogTitle,
} from "@/components/ui/dialog";
import type { IButtonKey } from "@/lib/models";
import { useSettings } from "@/lib/settings-context";
import { deviceFetch } from "@/lib/device-client";

const protocolIcons: Record<string, typeof Fingerprint> = {
  DS1990A: Fingerprint,
  Cyfral: Cpu,
  Metakom: Zap,
};

const protocolLabels: Record<string, string> = {
  DS1990A: "DS1990A (Dallas)",
  Cyfral: "Cyfral (DC)",
  Metakom: "Metakom (TM)",
};

type EmuState = "loading" | "active" | "inactive";

export function EmulatePageClient() {
  const [recentKeys, setRecentKeys] = useState<IButtonKey[]>([]);
  const [allKeys, setAllKeys] = useState<IButtonKey[]>([]);
  const [selectedKey, setSelectedKey] = useState<IButtonKey | null>(null);
  const [emuState, setEmuState] = useState<EmuState>("inactive");
  const [readerResponse, setReaderResponse] = useState<string | null>(null);
  const [librarySearch, setLibrarySearch] = useState("");
  const [dialogOpen, setDialogOpen] = useState(false);
  const [loadingKeys, setLoadingKeys] = useState(false);
  const { settings } = useSettings();

  const handleLoadDeviceKeys = useCallback(async () => {
    setLoadingKeys(true);
    try {
      const response = await deviceFetch("/api/keys");
      if (!response.ok) throw new Error("Не удалось загрузить библиотеку ESP32");
      const data = (await response.json()) as Array<
        IButtonKey & { uptimeSeconds?: number }
      >;
      const recent = [...data].sort(
        (a, b) => (b.uptimeSeconds ?? 0) - (a.uptimeSeconds ?? 0)
      );
      setAllKeys(data);
      setRecentKeys(recent.slice(0, 3));
      toast.success("Загружено ключей с ESP32: " + data.length);
    } catch (error) {
      toast.error(
        error instanceof Error
          ? error.message
          : "Проверьте подключение к ESP32 и разрешение локальной сети."
      );
    } finally {
      setLoadingKeys(false);
    }
  }, []);

  const filteredLibraryKeys = useMemo(() => {
    if (!librarySearch.trim()) return allKeys;
    const q = librarySearch.trim().toLowerCase();
    return allKeys.filter((k) => k.name.toLowerCase().includes(q));
  }, [allKeys, librarySearch]);

  const startEmulation = useCallback(async (key: IButtonKey) => {
    try {
      const response = await deviceFetch("/api/emulate", {
        method: "POST",
        headers: { "Content-Type": "application/json" },
        body: JSON.stringify({ keyId: key.keyId, protocol: key.protocol }),
      });
      if (!response.ok) throw new Error("ESP32 не смог запустить эмуляцию");
      setSelectedKey(key);
      setEmuState("active");
      setReaderResponse(null);
      setDialogOpen(false);
      toast.success("Эмуляция запущена на ESP32");
    } catch (error) {
      toast.error(
        error instanceof Error ? error.message : "Не удалось связаться с ESP32"
      );
    }
  }, []);

  const handleSimulateRead = useCallback(async () => {
    try {
      const response = await deviceFetch("/api/emulate");
      if (!response.ok) throw new Error("Не удалось получить состояние эмуляции");
      const status = (await response.json()) as { active?: boolean };
      setReaderResponse(
        status.active
          ? "Эмуляция активна; ожидается запрос внешнего считывателя."
          : "Эмуляция выключена на устройстве."
      );
    } catch (error) {
      toast.error(
        error instanceof Error ? error.message : "Ошибка связи с ESP32"
      );
    }
  }, []);

  const handleStopEmulation = useCallback(async () => {
    try {
      const response = await deviceFetch("/api/emulate", { method: "DELETE" });
      if (!response.ok) throw new Error("ESP32 не подтвердил остановку эмуляции");
      setEmuState("inactive");
      setSelectedKey(null);
      setReaderResponse(null);
      toast.success("Эмуляция остановлена");
    } catch (error) {
      toast.error(
        error instanceof Error ? error.message : "Не удалось остановить эмуляцию"
      );
    }
  }, []);

  if (emuState === "active" && selectedKey) {
    const ProtocolIcon = protocolIcons[selectedKey.protocol] ?? Fingerprint;

    return (
      <div className="container mx-auto px-4 py-12 animate-in fade-in slide-in-from-bottom-4 duration-500">
        <div className="mx-auto max-w-lg space-y-8">
          <div className="flex items-center gap-3">
            <Button variant="ghost" size="icon" onClick={handleStopEmulation}>
              <ArrowLeft className="h-5 w-5" />
            </Button>
            <div>
              <h1 className="text-2xl font-bold tracking-tight">Эмуляция</h1>
              <p className="text-sm text-muted-foreground">
                Ключ эмулируется на контактах 1-Wire
              </p>
            </div>
          </div>

          <div className="rounded-xl border-2 border-emerald-300 bg-emerald-50 p-6 text-center space-y-3 animate-in fade-in duration-300">
            <div className="flex justify-center">
              <span className="relative flex h-4 w-4">
                <span className="absolute inline-flex h-full w-full animate-ping rounded-full bg-emerald-400 opacity-75" />
                <span className="relative inline-flex h-4 w-4 rounded-full bg-emerald-500" />
              </span>
            </div>
            <p className="text-lg font-semibold text-emerald-800">
              Эмуляция активна
            </p>
            <p className="text-sm text-emerald-600">
              Ключ отвечает на запросы считывателя по протоколу 1-Wire
            </p>
          </div>

          <Card>
            <CardContent className="p-5 space-y-4">
              <div className="flex items-center gap-3">
                <div className="flex h-12 w-12 items-center justify-center rounded-xl bg-primary/10 text-primary">
                  <ProtocolIcon className="h-6 w-6" />
                </div>
                <div>
                  <p className="font-semibold text-lg">{selectedKey.name}</p>
                  <p className="text-sm text-muted-foreground">
                    {protocolLabels[selectedKey.protocol]}
                  </p>
                </div>
              </div>

              <div className="space-y-2">
                <div className="flex items-center justify-between rounded-lg bg-muted/50 px-4 py-2.5">
                  <span className="text-sm font-medium text-muted-foreground">
                    ID ключа
                  </span>
                  <code className="font-mono text-sm tracking-wider">
                    {selectedKey.keyId}
                  </code>
                </div>
                <div className="flex items-center justify-between rounded-lg bg-muted/50 px-4 py-2.5">
                  <span className="text-sm font-medium text-muted-foreground">
                    Длина
                  </span>
                  <span className="text-sm">
                    {selectedKey.keyId.length} hex-символов
                  </span>
                </div>
              </div>
            </CardContent>
          </Card>

          <Card>
            <CardHeader>
              <CardTitle className="flex items-center gap-2 text-lg">
                <Wifi className="h-4 w-4 text-primary" />
                Шина 1-Wire
              </CardTitle>
            </CardHeader>
            <CardContent className="space-y-4">
              <div className="flex items-center gap-3 rounded-lg border bg-muted/20 px-4 py-3">
                <Wifi className="h-5 w-5 text-emerald-500" />
                <div className="text-sm">
                  <p className="font-medium text-emerald-700">
                    Подключение активно
                  </p>
                  <p className="text-muted-foreground">
                    Ключ {selectedKey.name} эмулируется на контактах 1-Wire
                  </p>
                </div>
              </div>

              <div className="space-y-3">
                <p className="text-sm font-medium">Проверка эмуляции</p>
                <p className="text-xs text-muted-foreground">
                  Нажмите кнопку, чтобы симулировать запрос от считывателя к
                  контактам 1-Wire
                </p>
                <Button
                  onClick={handleSimulateRead}
                  className="w-full"
                  
                >
                  <RefreshCw className="mr-2 h-4 w-4" />
                  Проверить состояние ESP32
                </Button>

                {readerResponse && (
                  <div className="rounded-lg border border-emerald-200 bg-emerald-50 p-4 space-y-2 animate-in fade-in duration-300">
                    <div className="flex items-center gap-2 text-emerald-700">
                      <Badge className="bg-emerald-200 text-emerald-800 hover:bg-emerald-200">
                        Успешно
                      </Badge>
                      <span className="text-sm font-medium">
                        Статус эмуляции
                      </span>
                    </div>
                    <div className="flex items-center justify-between rounded bg-emerald-100/50 px-3 py-2">
                      <span className="text-xs font-medium text-emerald-600">
                        Состояние устройства
                      </span>
                      <code className="font-mono text-sm tracking-wider text-emerald-800">
                        {readerResponse}
                      </code>
                    </div>
                  </div>
                )}
              </div>
            </CardContent>
          </Card>

          <Button
            variant="destructive"
            size="lg"
            onClick={handleStopEmulation}
            className="w-full"
          >
            <Square className="mr-2 h-4 w-4" />
            Остановить эмуляцию
          </Button>
        </div>
      </div>
    );
  }

  return (
    <div className="container mx-auto px-4 py-12 animate-in fade-in slide-in-from-bottom-4 duration-500">
      <div className="mx-auto max-w-2xl">
        <div className="mb-8 space-y-2">
          <h1 className="text-3xl font-bold tracking-tight">Эмуляция</h1>
          <p className="text-muted-foreground">
            Выберите ключ из библиотеки microSD подключённого ESP32 для эмуляции на контактах 1-Wire.
          </p>
          <Button onClick={handleLoadDeviceKeys} disabled={loadingKeys}>
            <RefreshCw className="mr-2 h-4 w-4" />
            {loadingKeys ? "Загрузка..." : "Загрузить ключи с ESP32"}
          </Button>
        </div>

        <div className="space-y-8">
          <section>
            <h2 className="mb-4 text-lg font-semibold flex items-center gap-2">
              <Radio className="h-4 w-4 text-primary" />
              Последние считанные
            </h2>

            {recentKeys.length === 0 ? (
              <Card>
                <CardContent className="flex flex-col items-center justify-center py-10 text-center space-y-3">
                  <div className="flex h-12 w-12 items-center justify-center rounded-full bg-muted">
                    <Fingerprint className="h-6 w-6 text-muted-foreground" />
                  </div>
                  <p className="text-sm text-muted-foreground">
                    Нет последних считанных ключей
                  </p>
                  <p className="text-xs text-muted-foreground">
                    Считайте ключ на странице чтения, и он появится здесь
                  </p>
                  <a href="/read">
                    <Button variant="outline" size="sm">
                      Перейти к чтению
                    </Button>
                  </a>
                </CardContent>
              </Card>
            ) : (
              <div className="grid gap-3">
                {recentKeys.map((key) => {
                  const ProtocolIcon =
                    protocolIcons[key.protocol] ?? Fingerprint;
                  return (
                    <button
                      key={key.id}
                      onClick={() => startEmulation(key)}
                      className="flex items-center gap-4 rounded-xl border bg-card p-4 text-left transition-colors hover:bg-accent hover:text-accent-foreground cursor-pointer"
                    >
                      <div className="flex h-10 w-10 shrink-0 items-center justify-center rounded-lg bg-primary/10 text-primary">
                        <ProtocolIcon className="h-5 w-5" />
                      </div>
                      <div className="min-w-0 flex-1">
                        <p className="font-medium truncate">{key.name}</p>
                        <p className="text-xs text-muted-foreground">
                          {protocolLabels[key.protocol]}
                        </p>
                      </div>
                      <code className="shrink-0 font-mono text-xs text-muted-foreground tracking-wider">
                        {key.keyId}
                      </code>
                    </button>
                  );
                })}
              </div>
            )}
          </section>

          <section>
            <div className="relative">
              <div className="absolute inset-0 flex items-center">
                <span className="w-full border-t" />
              </div>
              <div className="relative flex justify-center text-xs uppercase">
                <span className="bg-background px-2 text-muted-foreground">
                  ИЛИ
                </span>
              </div>
            </div>

            <div className="mt-6 text-center">
              <Dialog open={dialogOpen} onOpenChange={setDialogOpen}>
                <Button
                  variant="outline"
                  size="lg"
                  className="w-full sm:w-auto"
                  onClick={() => setDialogOpen(true)}
                >
                  <Library className="mr-2 h-4 w-4" />
                  Выбрать из библиотеки
                </Button>
                <DialogContent className="sm:max-w-md">
                  <DialogHeader>
                    <DialogTitle>Выбрать ключ из библиотеки</DialogTitle>
                  </DialogHeader>
                  <div className="space-y-4">
                    {settings.searchBar && (
                      <div className="relative">
                        <Search className="absolute left-3 top-1/2 h-4 w-4 -translate-y-1/2 text-muted-foreground" />
                        <Input
                          placeholder="Поиск по названию..."
                          value={librarySearch}
                          onChange={(e) => setLibrarySearch(e.target.value)}
                          className="pl-9"
                          autoFocus
                          data-virtual-keyboard
                        />
                      </div>
                    )}

                    <div className="max-h-72 space-y-2 overflow-y-auto">
                      {filteredLibraryKeys.length === 0 ? (
                        <div className="flex flex-col items-center justify-center py-8 text-center space-y-2">
                          <div className="flex h-10 w-10 items-center justify-center rounded-full bg-muted">
                            <Search className="h-5 w-5 text-muted-foreground" />
                          </div>
                          <p className="text-sm text-muted-foreground">
                            {allKeys.length === 0
                              ? "Библиотека пуста"
                              : "Ничего не найдено"}
                          </p>
                        </div>
                      ) : (
                        filteredLibraryKeys.map((key) => {
                          const ProtocolIcon =
                            protocolIcons[key.protocol] ?? Fingerprint;
                          return (
                            <button
                              key={key.id}
                              onClick={() => startEmulation(key)}
                              className="flex w-full items-center gap-3 rounded-lg border bg-card p-3 text-left transition-colors hover:bg-accent hover:text-accent-foreground cursor-pointer"
                            >
                              <div className="flex h-8 w-8 shrink-0 items-center justify-center rounded-lg bg-primary/10 text-primary">
                                <ProtocolIcon className="h-4 w-4" />
                              </div>
                              <div className="min-w-0 flex-1">
                                <p className="text-sm font-medium truncate">
                                  {key.name}
                                </p>
                                <p className="text-xs text-muted-foreground">
                                  {protocolLabels[key.protocol]} &middot;{" "}
                                  {key.keyId}
                                </p>
                              </div>
                            </button>
                          );
                        })
                      )}
                    </div>
                  </div>
                </DialogContent>
              </Dialog>
            </div>
          </section>
        </div>
      </div>
    </div>
  );
}
