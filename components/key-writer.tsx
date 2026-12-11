"use client";

import { useState, useCallback, useRef, useEffect, useMemo } from "react";
import {
  PenLine,
  RefreshCw,
  CheckCircle2,
  XCircle,
  Fingerprint,
  Cpu,
  Zap,
  ClipboardPaste,
  ShieldCheck,
  Library,
  Search,
} from "lucide-react";
import { Button } from "@/components/ui/button";
import { Input } from "@/components/ui/input";
import {
  Dialog,
  DialogContent,
  DialogHeader,
  DialogTitle,
} from "@/components/ui/dialog";

import { Card, CardContent, CardHeader, CardTitle } from "@/components/ui/card";
import { Badge } from "@/components/ui/badge";
import { Skeleton } from "@/components/ui/skeleton";
import { toast } from "sonner";
import type { KeyProtocol, IButtonKey } from "@/lib/models";
import { useSettings } from "@/lib/settings-context";
import { deviceFetch } from "@/lib/device-client";

type WriteState = "idle" | "writing" | "success" | "error";

const protocolLabels: Record<KeyProtocol, string> = {
  DS1990A: "DS1990A (Dallas)",
  Cyfral: "Cyfral (DC)",
  Metakom: "Metakom (TM)",
};

const protocolIcons: Record<KeyProtocol, typeof Fingerprint> = {
  DS1990A: Fingerprint,
  Cyfral: Cpu,
  Metakom: Zap,
};

function detectProtocol(keyId: string): KeyProtocol | null {
  const clean = keyId.replace(/[^0-9A-Fa-f]/g, "");
  if (clean.length === 16) return "DS1990A";
  if (clean.length === 6) return "Cyfral";
  if (clean.length === 8) return "Metakom";
  return null;
}

function formatKeyId(raw: string): string {
  return raw.replace(/[^0-9A-Fa-f]/g, "").toUpperCase();
}

export function KeyWriter({
  initialKeyId,
  initialProtocol,
}: {
  initialKeyId?: string;
  initialProtocol?: KeyProtocol;
}) {
  const [keyIdInput, setKeyIdInput] = useState(initialKeyId ?? "");
  const [protocol, setProtocol] = useState<KeyProtocol | null>(
    initialProtocol ?? (initialKeyId ? detectProtocol(initialKeyId) : null)
  );
  const [state, setState] = useState<WriteState>("idle");
  const [writing, setWriting] = useState(false);
  const [writtenKeyId, setWrittenKeyId] = useState<string | null>(null);
  const [verifyResult, setVerifyResult] = useState<boolean | null>(null);
  const [verifying, setVerifying] = useState(false);
  const timerRef = useRef<ReturnType<typeof setTimeout> | null>(null);
  const [dialogOpen, setDialogOpen] = useState(false);
  const [keys, setKeys] = useState<IButtonKey[]>([]);
  const [loading, setLoading] = useState(false);
  const [searchQuery, setSearchQuery] = useState("");
  const { settings } = useSettings();

  const handleKeyIdChange = useCallback((value: string) => {
    setKeyIdInput(value);
    setProtocol(detectProtocol(value));
    setState("idle");
    setWrittenKeyId(null);
    setVerifyResult(null);
  }, []);

  const handlePaste = useCallback(async () => {
    try {
      const text = await navigator.clipboard.readText();
      handleKeyIdChange(text);
      toast.success("ID вставлен из буфера");
    } catch {
      toast.error("Не удалось прочитать буфер обмена");
    }
  }, [handleKeyIdChange]);

  const handleWrite = useCallback(async () => {
    const clean = formatKeyId(keyIdInput);
    if (!clean) {
      toast.error("Введите ID ключа");
      return;
    }

    const detected = protocol ?? detectProtocol(clean);
    if (!detected) {
      toast.error(
        "Не удалось определить протокол. Проверьте формат ID (6, 8 или 16 hex-символов)"
      );
      return;
    }

    setWriting(true);
    setState("writing");
    setVerifyResult(null);

    const toastId = toast.loading("Записываем ключ на таблетку...");

    try {
      const res = await deviceFetch("/api/write", {
        method: "POST",
        headers: { "Content-Type": "application/json" },
        body: JSON.stringify({ keyId: clean, protocol: detected }),
      });

      if (!res.ok) {
        const err = await res.json();
        throw new Error(err.error || "Ошибка запуска записи");
      }

      const started = (await res.json()) as { writtenKeyId?: string };
      const deadline = Date.now() + 15_000;
      let completed = false;

      while (Date.now() < deadline) {
        const statusResponse = await deviceFetch("/api/write/status");
        if (!statusResponse.ok) {
          throw new Error("Не удалось получить состояние записи");
        }

        const status = (await statusResponse.json()) as {
          state?: string;
          error?: string;
        };

        if (status.state === "success") {
          completed = true;
          break;
        }
        if (status.state === "error") {
          throw new Error(status.error || "ESP32 сообщил об ошибке записи");
        }

        await new Promise((resolve) => setTimeout(resolve, 250));
      }

      if (!completed) {
        throw new Error("Истекло время ожидания завершения записи");
      }

      setWrittenKeyId(started.writtenKeyId ?? clean);
      setState("success");
      toast.success("ESP32 подтвердил завершение записи", { id: toastId });
    } catch (err) {
      setState("error");
      toast.error(
        err instanceof Error ? err.message : "Не удалось записать ключ",
        { id: toastId }
      );
    } finally {
      setWriting(false);
    }
  }, [keyIdInput, protocol]);

  const handleVerify = useCallback(async () => {
    if (!writtenKeyId) return;
    setVerifying(true);
    setVerifyResult(null);

    const toastId = toast.loading("Проверяем записанный ключ на ESP32...");

    try {
      const startResponse = await deviceFetch("/api/read/start", {
        method: "POST",
      });
      if (!startResponse.ok) {
        throw new Error("Не удалось запустить проверочное чтение");
      }

      const deadline = Date.now() + 15_000;
      while (Date.now() < deadline) {
        const response = await deviceFetch("/api/read");
        if (!response.ok) {
          throw new Error("Ошибка чтения с ESP32: HTTP " + response.status);
        }

        const result = (await response.json()) as {
          valid?: boolean;
          id_hex?: string;
          protocol_name?: string;
        };

        if (result.valid && result.id_hex) {
          const matches =
            result.id_hex.replace(/[^0-9A-Fa-f]/g, "").toUpperCase() ===
            writtenKeyId.replace(/[^0-9A-Fa-f]/g, "").toUpperCase();

          setVerifyResult(matches);
          if (matches) {
            toast.success("Считанный ID совпадает с записанным", { id: toastId });
          } else {
            toast.error(
              "Считанный ID не совпадает. Получено: " + result.id_hex,
              { id: toastId }
            );
          }
          return;
        }

        await new Promise((resolve) => setTimeout(resolve, 300));
      }

      throw new Error("Ключ не обнаружен при проверочном чтении за 15 секунд");
    } catch (error) {
      setVerifyResult(false);
      toast.error(
        error instanceof Error ? error.message : "Проверка чтением не удалась",
        { id: toastId }
      );
    } finally {
      setVerifying(false);
    }
  }, [writtenKeyId]);

  const handleReset = useCallback(() => {
    if (timerRef.current) clearTimeout(timerRef.current);
    setState("idle");
    setWrittenKeyId(null);
    setVerifyResult(null);
    setWriting(false);
    setVerifying(false);
  }, []);

  const handleLibraryDialogChange = useCallback((open: boolean) => {
    if (open) {
      setLoading(true);
      setSearchQuery("");
    }
    setDialogOpen(open);
  }, []);

  useEffect(() => {
    if (!dialogOpen) return;
    let active = true;
    deviceFetch("/api/keys")
      .then((res) => {
        if (!res.ok) throw new Error("Ошибка загрузки");
        return res.json();
      })
      .then((data) => {
        if (active) setKeys(data);
      })
      .catch(() => {
        if (active) toast.error("Не удалось загрузить библиотеку ключей");
      })
      .finally(() => {
        if (active) setLoading(false);
      });
    return () => {
      active = false;
    };
  }, [dialogOpen]);

  const filteredKeys = useMemo(
    () =>
      keys.filter((k) =>
        searchQuery.trim()
          ? k.name.toLowerCase().includes(searchQuery.trim().toLowerCase())
          : true
      ),
    [keys, searchQuery]
  );

  const detected = protocol ?? detectProtocol(keyIdInput);

  return (
    <div className="space-y-8">
      <Card>
        <CardHeader>
          <CardTitle className="flex items-center gap-2 text-xl">
            <PenLine className="h-5 w-5 text-primary" />
            Запись iButton-ключа
          </CardTitle>
        </CardHeader>
        <CardContent className="space-y-6">
          <div className="flex flex-col items-center gap-4 py-8">
            {state === "idle" && (
              <div className="w-full max-w-md space-y-6 animate-in fade-in slide-in-from-bottom-4 duration-500">
                <div className="flex flex-col items-center gap-4">
                  <div className="flex h-24 w-24 items-center justify-center rounded-full bg-primary/10 text-primary">
                    <PenLine className="h-12 w-12" />
                  </div>
                  <p className="text-lg font-medium">
                    Вставьте ID ключа для записи
                  </p>
                  <p className="text-sm text-muted-foreground text-center">
                    Введите ID считанного ключа вручную или используйте ID со
                    страницы чтения.
                    <br />
                    Поддерживаются форматы DS1990A, Cyfral и Metakom.
                  </p>
                </div>

                <div className="space-y-3">
                  <label className="text-sm font-medium">ID ключа</label>
                  <div className="flex gap-2">
                    <div className="relative flex-1">
                      <Input
                        placeholder="Например: C10000001234AB"
                        value={keyIdInput}
                        onChange={(e) => handleKeyIdChange(e.target.value)}
                        className="font-mono tracking-wider pr-9"
                      />
                      {keyIdInput && (
                        <button
                          onClick={() => handleKeyIdChange("")}
                          className="absolute right-3 top-1/2 -translate-y-1/2 text-muted-foreground hover:text-foreground text-sm"
                        >
                          ✕
                        </button>
                      )}
                    </div>
                    <Button
                      variant="outline"
                      size="icon"
                      onClick={handlePaste}
                      title="Вставить из буфера"
                    >
                      <ClipboardPaste className="h-4 w-4" />
                    </Button>
                  </div>
                  <Button
                    variant="outline"
                    className="w-full"
                    onClick={() => handleLibraryDialogChange(true)}
                  >
                    <Library className="mr-2 h-4 w-4" />
                    Выбрать из библиотеки
                  </Button>
                  {keyIdInput && detected && (
                    <div className="flex items-center gap-2 rounded-lg border bg-muted/30 px-3 py-2">
                      {(() => {
                        const Icon = protocolIcons[detected];
                        return <Icon className="h-4 w-4 text-primary" />;
                      })()}
                      <span className="text-sm font-medium">
                        Определён протокол: {protocolLabels[detected]}
                      </span>
                      <Badge variant="outline" className="ml-auto text-xs">
                        {formatKeyId(keyIdInput).length} символов
                      </Badge>
                    </div>
                  )}
                  {keyIdInput && !detected && (
                    <p className="text-sm text-destructive">
                      Неизвестный формат. Введите 6 (Cyfral), 8 (Metakom) или 16
                      (DS1990A) hex-символов.
                    </p>
                  )}
                </div>

                <Button
                  size="lg"
                  className="w-full"
                  onClick={handleWrite}
                  disabled={!detected || writing}
                >
                  <PenLine className="mr-2 h-4 w-4" />
                  Записать на таблетку
                </Button>
              </div>
            )}

            <Dialog open={dialogOpen} onOpenChange={handleLibraryDialogChange}>
              <DialogContent className="sm:max-w-md">
                <DialogHeader>
                  <DialogTitle>Библиотека ключей</DialogTitle>
                </DialogHeader>
                {loading ? (
                  <div className="space-y-3 py-4">
                    {[1, 2, 3].map((i) => (
                      <Skeleton key={i} className="h-20 w-full rounded-lg" />
                    ))}
                  </div>
                ) : (
                  <>
                    {settings.searchBar && (
                      <div className="relative">
                        <Search className="absolute left-3 top-1/2 h-4 w-4 -translate-y-1/2 text-muted-foreground" />
                        <Input
                          placeholder="Поиск по названию..."
                          value={searchQuery}
                          onChange={(e) => setSearchQuery(e.target.value)}
                          className="pl-9"
                          autoFocus
                          data-virtual-keyboard
                        />
                      </div>
                    )}
                    {keys.length === 0 ? (
                      <div className="flex flex-col items-center justify-center py-10 text-center space-y-3">
                        <div className="flex h-12 w-12 items-center justify-center rounded-full bg-muted">
                          <Library className="h-6 w-6 text-muted-foreground" />
                        </div>
                        <p className="text-base font-medium">
                          Библиотека пуста
                        </p>
                        <p className="text-sm text-muted-foreground">
                          Сохраните ключ после чтения, и он появится здесь
                        </p>
                      </div>
                    ) : (
                      <div className="max-h-80 space-y-2 overflow-y-auto pr-1">
                        {filteredKeys.length === 0 ? (
                          <div className="flex flex-col items-center justify-center py-8 text-center space-y-2">
                            <div className="flex h-10 w-10 items-center justify-center rounded-full bg-muted">
                              <Search className="h-5 w-5 text-muted-foreground" />
                            </div>
                            <p className="text-sm font-medium">
                              Ничего не найдено
                            </p>
                            <Button
                              variant="outline"
                              size="sm"
                              onClick={() => setSearchQuery("")}
                            >
                              Сбросить поиск
                            </Button>
                          </div>
                        ) : (
                          filteredKeys.map((key) => {
                            const Icon =
                              protocolIcons[key.protocol] ?? Fingerprint;
                            return (
                              <button
                                key={key.id}
                                type="button"
                                onClick={() => {
                                  setKeyIdInput(key.keyId);
                                  setProtocol(key.protocol);
                                  setDialogOpen(false);
                                  toast.success(`Выбран ключ: ${key.name}`);
                                }}
                                className="w-full rounded-lg border bg-card p-3 text-left transition-colors hover:bg-accent hover:text-accent-foreground cursor-pointer"
                              >
                                <div className="flex items-start justify-between gap-2">
                                  <div className="min-w-0 flex-1 space-y-1">
                                    <div className="flex items-center gap-1.5">
                                      <Icon className="h-3.5 w-3.5 text-primary shrink-0" />
                                      <span className="text-sm font-medium truncate">
                                        {key.name}
                                      </span>
                                    </div>
                                    <div className="flex flex-wrap gap-x-4 gap-y-0.5 text-xs text-muted-foreground">
                                      <span>
                                        Протокол:{" "}
                                        <span className="font-medium text-foreground">
                                          {protocolLabels[key.protocol]}
                                        </span>
                                      </span>
                                      <span>
                                        ID:{" "}
                                        <code className="font-mono text-foreground tracking-wider">
                                          {key.keyId}
                                        </code>
                                      </span>
                                    </div>
                                  </div>
                                  <Badge
                                    variant="outline"
                                    className="shrink-0 text-[10px]"
                                  >
                                    Выбрать
                                  </Badge>
                                </div>
                              </button>
                            );
                          })
                        )}
                      </div>
                    )}
                  </>
                )}
              </DialogContent>
            </Dialog>

            {state === "writing" && (
              <div className="flex flex-col items-center gap-4 animate-in fade-in duration-300">
                <div className="flex h-24 w-24 items-center justify-center rounded-full bg-amber-100 text-amber-600">
                  <RefreshCw className="h-12 w-12 animate-spin" />
                </div>
                <p className="text-lg font-medium">Запись на таблетку...</p>
                <p className="text-sm text-muted-foreground text-center">
                  Идёт программирование чипа по протоколу 1-Wire.
                  <br />
                  Не отключайте таблетку до завершения записи.
                </p>
                <div className="flex gap-1.5">
                  {[0, 1, 2, 3, 4].map((i) => (
                    <div
                      key={i}
                      className="h-2 w-2 rounded-full bg-primary animate-pulse"
                      style={{ animationDelay: `${i * 0.2}s` }}
                    />
                  ))}
                </div>
              </div>
            )}

            {state === "success" && writtenKeyId && (
              <div className="w-full max-w-md space-y-6 animate-in fade-in slide-in-from-bottom-4 duration-500">
                <div className="flex flex-col items-center gap-3">
                  <div className="flex h-20 w-20 items-center justify-center rounded-full bg-emerald-100 text-emerald-600">
                    <CheckCircle2 className="h-10 w-10" />
                  </div>
                  <div className="text-center">
                    <p className="text-lg font-medium text-emerald-700">
                      Запись выполнена успешно
                    </p>
                    <p className="text-sm text-muted-foreground">
                      Ключ записан на чистую таблетку iButton
                    </p>
                  </div>
                </div>

                <div className="rounded-lg border bg-muted/30 p-4 space-y-3">
                  <div className="flex items-center justify-between">
                    <span className="text-sm font-medium">Протокол</span>
                    <span className="inline-flex items-center gap-1.5 rounded-full border bg-background px-3 py-1 text-sm font-medium">
                      {protocol &&
                        (() => {
                          const Icon = protocolIcons[protocol];
                          return <Icon className="h-3.5 w-3.5 text-primary" />;
                        })()}
                      {protocol && protocolLabels[protocol]}
                    </span>
                  </div>
                  <div className="flex items-center justify-between">
                    <span className="text-sm font-medium">Записан ID</span>
                    <code className="rounded bg-background px-3 py-1 font-mono text-sm tracking-wider text-emerald-700">
                      {writtenKeyId}
                    </code>
                  </div>
                </div>

                <div className="space-y-3">
                  <Button
                    className="w-full"
                    onClick={handleVerify}
                    disabled={verifying}
                    variant="secondary"
                  >
                    <ShieldCheck className="mr-2 h-4 w-4" />
                    {verifying
                      ? "Проверка..."
                      : verifyResult === null
                        ? "Проверить чтением"
                        : "Проверено — ID совпадает"}
                  </Button>

                  {verifyResult === true && (
                    <div className="rounded-lg border border-emerald-200 bg-emerald-50 p-4 space-y-2 animate-in fade-in duration-300">
                      <div className="flex items-center gap-2 text-emerald-700">
                        <Badge className="bg-emerald-200 text-emerald-800 hover:bg-emerald-200">
                          Успешно
                        </Badge>
                        <span className="text-sm font-medium">
                          Считыватель распознал записанный ключ
                        </span>
                      </div>
                      <div className="flex items-center justify-between rounded bg-emerald-100/50 px-3 py-2">
                        <span className="text-xs font-medium text-emerald-600">
                          Прочитан ID
                        </span>
                        <code className="font-mono text-sm tracking-wider text-emerald-800">
                          {writtenKeyId}
                        </code>
                      </div>
                    </div>
                  )}

                  <div className="flex gap-2">
                    <Button
                      className="flex-1"
                      onClick={() => {
                        setState("idle");
                        setKeyIdInput("");
                        setWrittenKeyId(null);
                        setVerifyResult(null);
                      }}
                    >
                      <PenLine className="mr-2 h-4 w-4" />
                      Записать ещё
                    </Button>
                    <Button variant="outline" onClick={handleReset}>
                      <RefreshCw className="h-4 w-4" />
                    </Button>
                  </div>
                </div>
              </div>
            )}

            {state === "error" && (
              <div className="flex flex-col items-center gap-4 animate-in fade-in duration-300">
                <div className="flex h-24 w-24 items-center justify-center rounded-full bg-red-100 text-red-600">
                  <XCircle className="h-12 w-12" />
                </div>
                <p className="text-lg font-medium">Ошибка записи</p>
                <p className="text-sm text-muted-foreground text-center">
                  Не удалось записать ключ на таблетку.
                  <br />
                  Проверьте контакт таблетки со считывателем и попробуйте снова.
                </p>
                <Button size="lg" onClick={handleReset}>
                  <RefreshCw className="mr-2 h-4 w-4" />
                  Попробовать снова
                </Button>
              </div>
            )}
          </div>
        </CardContent>
      </Card>
    </div>
  );
}
