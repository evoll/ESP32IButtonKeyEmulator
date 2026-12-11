"use client";

import { useState, useCallback, useRef, useEffect } from "react";
import { useRouter } from "next/navigation";
import {
  KeyRound,
  RefreshCw,
  Save,
  Cpu,
  Fingerprint,
  Zap,
  Pen,
} from "lucide-react";
import { Button } from "@/components/ui/button";
import { Input } from "@/components/ui/input";
import { Card, CardContent, CardHeader, CardTitle } from "@/components/ui/card";
import { toast } from "sonner";
import type { KeyProtocol } from "@/lib/models";
import { deviceFetch } from "@/lib/device-client";

type ReaderState = "waiting" | "detecting" | "success";

const protocolLabels: Record<KeyProtocol, string> = {
  DS1990A: "DS1990A (Dallas)",
  Cyfral: "Cyfral (DC)",
  Metakom: "Metakom (TM)",
};

function parseDeviceProtocol(protocolName: string): KeyProtocol | null {
  switch (protocolName) {
    case "DS1990A":
      return "DS1990A";
    case "Cyfral":
      return "Cyfral";
    case "Metakom":
      return "Metakom";
    default:
      return null;
  }
}

export function KeyReader() {
  const router = useRouter();
  const [state, setState] = useState<ReaderState>("waiting");
  const [protocol, setProtocol] = useState<KeyProtocol | null>(null);
  const [keyId, setKeyId] = useState<string>("");
  const [saveName, setSaveName] = useState<string>("");
  const [saving, setSaving] = useState(false);
  const [reading, setReading] = useState(false);
  const readAbortRef = useRef<AbortController | null>(null);

  useEffect(() => () => readAbortRef.current?.abort(), []);

  const startReading = useCallback(async () => {
    if (reading) return;

    const controller = new AbortController();
    readAbortRef.current = controller;
    setReading(true);
    setState("detecting");
    setProtocol(null);
    setKeyId("");
    setSaveName("");

    try {
      const startResponse = await deviceFetch("/api/read/start", {
        method: "POST",
        signal: controller.signal,
      });
      if (!startResponse.ok) {
        throw new Error("Не удалось запустить чтение на ESP32");
      }

      const deadline = Date.now() + 20_000;
      while (Date.now() < deadline) {
        const response = await deviceFetch("/api/read", {
          signal: controller.signal,
        });
        if (!response.ok) {
          throw new Error("Ошибка чтения с ESP32: HTTP " + response.status);
        }

        const result = (await response.json()) as {
          valid?: boolean;
          protocol_name?: string;
          id_hex?: string;
        };

        if (result.valid && result.id_hex) {
          const detectedProtocol = parseDeviceProtocol(result.protocol_name ?? "");
          if (!detectedProtocol) {
            throw new Error("ESP32 вернул неизвестный протокол ключа");
          }

          setProtocol(detectedProtocol);
          setKeyId(result.id_hex.toUpperCase());
          setState("success");
          toast.success("Ключ считан: " + protocolLabels[detectedProtocol]);
          return;
        }

        await new Promise((resolve) => setTimeout(resolve, 300));
      }

      throw new Error("Ключ не обнаружен за 20 секунд. Проверьте контакт с DS9092.");
    } catch (error) {
      setState("waiting");
      if (error instanceof Error && error.name === "AbortError") return;
      toast.error(
        error instanceof Error
          ? error.message
          : "Не удалось связаться с ESP32. Проверьте адрес и разрешение локальной сети."
      );
    } finally {
      setReading(false);
      readAbortRef.current = null;
    }
  }, [reading]);

  const handleSave = useCallback(async () => {
    if (!protocol || !keyId || !saveName.trim()) {
      toast.error("Укажите название ключа");
      return;
    }

    setSaving(true);
    const toastId = toast.loading("Сохраняем ключ...");

    try {
      const res = await deviceFetch("/api/keys", {
        method: "POST",
        headers: { "Content-Type": "application/json" },
        body: JSON.stringify({
          name: saveName.trim(),
          protocol,
          keyId,
        }),
      });

      if (!res.ok) {
        const err = await res.json();
        throw new Error(err.error || "Ошибка сохранения");
      }

      toast.success("Ключ сохранён в библиотеку", { id: toastId });
      setSaveName("");
      setState("waiting");
      setProtocol(null);
      setKeyId("");
    } catch (err) {
      toast.error(
        err instanceof Error ? err.message : "Не удалось сохранить ключ",
        { id: toastId }
      );
    } finally {
      setSaving(false);
    }
  }, [protocol, keyId, saveName]);

  const handleRetry = useCallback(() => {
    readAbortRef.current?.abort();
    setReading(false);
    setState("waiting");
    setProtocol(null);
    setKeyId("");
    setSaveName("");
  }, []);

  return (
    <div className="space-y-8">
      <Card>
        <CardHeader>
          <CardTitle className="flex items-center gap-2 text-xl">
            <KeyRound className="h-5 w-5 text-primary" />
            Чтение iButton-ключа
          </CardTitle>
        </CardHeader>
        <CardContent className="space-y-6">
          <div className="flex flex-col items-center gap-4 py-8">
            {state === "waiting" && (
              <div className="flex flex-col items-center gap-4 animate-in fade-in slide-in-from-bottom-4 duration-500">
                <div className="flex h-24 w-24 items-center justify-center rounded-full bg-primary/10 text-primary">
                  <KeyRound className="h-12 w-12" />
                </div>
                <p className="text-lg font-medium">
                  Поднесите iButton-ключ к контактам 1-Wire
                </p>
                <p className="text-sm text-muted-foreground">
                  Устройство автоматически определит протокол и считает ID
                </p>
                <Button size="lg" onClick={startReading} disabled={reading}>
                  <RefreshCw className="mr-2 h-4 w-4" />
                  Начать чтение
                </Button>
              </div>
            )}

            {state === "detecting" && (
              <div className="flex flex-col items-center gap-4 animate-in fade-in duration-300">
                <div className="flex h-24 w-24 items-center justify-center rounded-full bg-amber-100 text-amber-600">
                  <RefreshCw className="h-12 w-12 animate-spin" />
                </div>
                <p className="text-lg font-medium">Определение протокола...</p>
                <p className="text-sm text-muted-foreground">
                  Анализируем сигнал с контактов 1-Wire
                </p>
              </div>
            )}

            {state === "success" && protocol && (
              <div className="w-full max-w-md space-y-6 animate-in fade-in slide-in-from-bottom-4 duration-500">
                <div className="flex flex-col items-center gap-3">
                  <div className="flex h-20 w-20 items-center justify-center rounded-full bg-emerald-100 text-emerald-600">
                    <KeyRound className="h-10 w-10" />
                  </div>
                  <div className="text-center">
                    <p className="text-lg font-medium text-emerald-700">
                      Ключ обнаружен
                    </p>
                    <p className="text-sm text-muted-foreground">
                      Протокол определён автоматически
                    </p>
                  </div>
                </div>

                <div className="rounded-lg border bg-muted/30 p-4 space-y-3">
                  <div className="flex items-center justify-between">
                    <span className="text-sm font-medium">Протокол</span>
                    <div className="flex items-center gap-2">
                      <span className="inline-flex items-center gap-1.5 rounded-full border bg-background px-3 py-1 text-sm font-medium">
                        {protocol === "DS1990A" && (
                          <Fingerprint className="h-3.5 w-3.5 text-primary" />
                        )}
                        {protocol === "Cyfral" && (
                          <Cpu className="h-3.5 w-3.5 text-primary" />
                        )}
                        {protocol === "Metakom" && (
                          <Zap className="h-3.5 w-3.5 text-primary" />
                        )}
                        {protocolLabels[protocol]}
                      </span>
                    </div>
                  </div>
                  <div className="flex items-center justify-between">
                    <span className="text-sm font-medium">ID ключа</span>
                    <code className="rounded bg-background px-3 py-1 font-mono text-sm tracking-wider">
                      {keyId}
                    </code>
                  </div>
                  <div className="flex items-center justify-between">
                    <span className="text-sm font-medium">Формат</span>
                    <span className="text-sm text-muted-foreground">
                      {keyId.length} hex-символов
                    </span>
                  </div>
                </div>

                <div className="space-y-3">
                  <label className="text-sm font-medium">Название ключа</label>
                  <Input
                    placeholder="Например: Ключ от подъезда"
                    value={saveName}
                    onChange={(e) => setSaveName(e.target.value)}
                  />
                  <div className="flex gap-2">
                    <Button
                      className="flex-1"
                      onClick={handleSave}
                      disabled={saving || !saveName.trim()}
                    >
                      <Save className="mr-2 h-4 w-4" />
                      {saving ? "Сохранение..." : "Сохранить в библиотеку"}
                    </Button>
                    <Button
                      variant="outline"
                      onClick={() => router.push(`/write?id=${encodeURIComponent(keyId)}&protocol=${protocol}`)}
                    >
                      <Pen className="mr-2 h-4 w-4" />
                      На запись
                    </Button>
                    <Button variant="outline" onClick={handleRetry}>
                      <RefreshCw className="h-4 w-4" />
                    </Button>
                  </div>
                </div>
              </div>
            )}
          </div>
        </CardContent>
      </Card>
    </div>
  );
}
