"use client";

import { useState, useCallback, useEffect, useRef } from "react";
import { useRouter } from "next/navigation";
import {
  ArrowLeft,
  Fingerprint,
  Cpu,
  Zap,
  Wifi,
  WifiOff,
  Square,
  RefreshCw,
} from "lucide-react";
import { Button } from "@/components/ui/button";
import { Card, CardContent, CardHeader, CardTitle } from "@/components/ui/card";
import { Badge } from "@/components/ui/badge";
import { Skeleton } from "@/components/ui/skeleton";
import { toast } from "sonner";
import type { IButtonKey } from "@/lib/models";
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

export function KeyEmulator({ keyId }: { keyId: string }) {
  const router = useRouter();
  const [key, setKey] = useState<IButtonKey | null>(null);
  const [state, setState] = useState<EmuState>("loading");
  const [readerResponse, setReaderResponse] = useState<string | null>(null);
  const timerRef = useRef<ReturnType<typeof setTimeout> | null>(null);

  useEffect(() => {
    const controller = new AbortController();

    async function activateEmulation() {
      try {
        const response = await deviceFetch("/api/keys/" + encodeURIComponent(keyId), {
          signal: controller.signal,
        });
        if (!response.ok) throw new Error("Ключ не найден в библиотеке ESP32");
        const loadedKey = (await response.json()) as IButtonKey;

        const emulationResponse = await deviceFetch("/api/emulate", {
          method: "POST",
          headers: { "Content-Type": "application/json" },
          body: JSON.stringify({
            keyId: loadedKey.keyId,
            protocol: loadedKey.protocol,
          }),
          signal: controller.signal,
        });
        if (!emulationResponse.ok) {
          throw new Error("ESP32 не смог запустить эмуляцию");
        }

        setKey(loadedKey);
        setState("active");
        toast.success("Эмуляция запущена на ESP32");
      } catch (error) {
        if (error instanceof Error && error.name === "AbortError") return;
        toast.error(
          error instanceof Error ? error.message : "Не удалось подключиться к ESP32"
        );
        router.push("/library");
      }
    }

    activateEmulation();
    return () => {
      controller.abort();
      if (timerRef.current) clearTimeout(timerRef.current);
    };
  }, [keyId, router]);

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
      setState("inactive");
      toast.success("Эмуляция остановлена");
      setTimeout(() => router.push("/library"), 800);
    } catch (error) {
      toast.error(
        error instanceof Error ? error.message : "Не удалось остановить эмуляцию"
      );
    }
  }, [router]);

  if (state === "loading") {
    return (
      <div className="container mx-auto px-4 py-12">
        <div className="mx-auto max-w-lg space-y-6">
          <Skeleton className="h-8 w-48" />
          <Skeleton className="h-40 w-full" />
        </div>
      </div>
    );
  }

  const ProtocolIcon = key
    ? (protocolIcons[key.protocol] ?? Fingerprint)
    : Fingerprint;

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

        {state === "active" && (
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
        )}

        {state === "inactive" && (
          <div className="rounded-xl border-2 border-muted bg-muted/30 p-6 text-center space-y-3 animate-in fade-in duration-300">
            <WifiOff className="mx-auto h-8 w-8 text-muted-foreground" />
            <p className="text-lg font-semibold text-muted-foreground">
              Эмуляция выключена
            </p>
          </div>
        )}

        {key && (
          <Card>
            <CardContent className="p-5 space-y-4">
              <div className="flex items-center gap-3">
                <div className="flex h-12 w-12 items-center justify-center rounded-xl bg-primary/10 text-primary">
                  <ProtocolIcon className="h-6 w-6" />
                </div>
                <div>
                  <p className="font-semibold text-lg">{key.name}</p>
                  <p className="text-sm text-muted-foreground">
                    {protocolLabels[key.protocol]}
                  </p>
                </div>
              </div>

              <div className="space-y-2">
                <div className="flex items-center justify-between rounded-lg bg-muted/50 px-4 py-2.5">
                  <span className="text-sm font-medium text-muted-foreground">
                    ID ключа
                  </span>
                  <code className="font-mono text-sm tracking-wider">
                    {key.keyId}
                  </code>
                </div>
                <div className="flex items-center justify-between rounded-lg bg-muted/50 px-4 py-2.5">
                  <span className="text-sm font-medium text-muted-foreground">
                    Длина
                  </span>
                  <span className="text-sm">
                    {key.keyId.length} hex-символов
                  </span>
                </div>
              </div>
            </CardContent>
          </Card>
        )}

        {state === "active" && (
          <>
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
                      Ключ {key?.name} эмулируется на контактах 1-Wire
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
          </>
        )}

        {state === "inactive" && (
          <Button
            variant="outline"
            size="lg"
            onClick={() => router.push("/library")}
            className="w-full"
          >
            <ArrowLeft className="mr-2 h-4 w-4" />
            Вернуться в библиотеку
          </Button>
        )}
      </div>
    </div>
  );
}
