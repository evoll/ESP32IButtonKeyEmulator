"use client";

import { useState, useMemo, useCallback } from "react";
import { useRouter } from "next/navigation";
import {
  Library,
  Search,
  Trash2,
  Radio,
  PenLine,
  Calendar,
  Fingerprint,
  Cpu,
  Zap,
  RefreshCw,
} from "lucide-react";
import { Button } from "@/components/ui/button";
import { Input } from "@/components/ui/input";
import { Card, CardContent } from "@/components/ui/card";
import { toast } from "sonner";
import type { IButtonKey, KeyProtocol } from "@/lib/models";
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

function formatDate(iso: string): string {
  if (!iso) return "Время неизвестно";
  const d = new Date(iso);
  if (Number.isNaN(d.getTime())) return "Время неизвестно";
  return d.toLocaleDateString("ru-RU", {
    day: "numeric",
    month: "long",
    year: "numeric",
    hour: "2-digit",
    minute: "2-digit",
  });
}

export function KeyLibrary({ initialKeys }: { initialKeys: IButtonKey[] }) {
  const router = useRouter();
  const [keys, setKeys] = useState<IButtonKey[]>(initialKeys);
  const [search, setSearch] = useState("");
  const [deleting, setDeleting] = useState<string | null>(null);
  const [loadingDevice, setLoadingDevice] = useState(false);
  const [selectedForEmulation, setSelectedForEmulation] = useState<
    string | null
  >(null);

  const filteredKeys = useMemo(() => {
    if (!search.trim()) return keys;
    const q = search.trim().toLowerCase();
    return keys.filter((k) => k.name.toLowerCase().includes(q));
  }, [keys, search]);

  const handleDelete = useCallback(async (id: string) => {
    setDeleting(id);
    const toastId = toast.loading("Удаляем ключ...");

    try {
      const res = await deviceFetch(`/api/keys/${encodeURIComponent(id)}`, { method: "DELETE" });
      if (!res.ok) {
        const err = await res.json();
        throw new Error(err.error || "Ошибка удаления");
      }
      setKeys((prev) => prev.filter((k) => k.id !== id));
      toast.success("Ключ удалён", { id: toastId });
    } catch (err) {
      toast.error(
        err instanceof Error ? err.message : "Не удалось удалить ключ",
        { id: toastId }
      );
    } finally {
      setDeleting(null);
    }
  }, []);

  const handleLoadFromDevice = useCallback(async () => {
    setLoadingDevice(true);
    try {
      const response = await deviceFetch("/api/keys");
      if (!response.ok) throw new Error("Не удалось загрузить библиотеку ESP32");
      const data = (await response.json()) as IButtonKey[];
      setKeys(data);
      toast.success("Загружено ключей с ESP32: " + data.length);
    } catch (error) {
      toast.error(
        error instanceof Error
          ? error.message
          : "Проверьте подключение к ESP32 и разрешение локальной сети."
      );
    } finally {
      setLoadingDevice(false);
    }
  }, []);

  const handleSelectForEmulation = useCallback(
    (id: string) => {
      setSelectedForEmulation(id);
      router.push(`/emulate?id=${id}`);
    },
    [router]
  );

  const handleWrite = useCallback(
    (id: string, protocol: KeyProtocol) => {
      router.push(`/write?id=${encodeURIComponent(id)}&protocol=${protocol}`);
    },
    [router]
  );

  if (keys.length === 0) {
    return (
      <div className="flex flex-col items-center justify-center py-20 text-center space-y-4 animate-in fade-in duration-500">
        <div className="flex h-16 w-16 items-center justify-center rounded-full bg-muted">
          <Library className="h-8 w-8 text-muted-foreground" />
        </div>
        <p className="text-lg font-medium">Библиотека пуста</p>
        <p className="text-sm text-muted-foreground">
          Сохраните ключ после чтения, и он появится здесь
        </p>
        <Button onClick={handleLoadFromDevice} disabled={loadingDevice}>
          <RefreshCw className="mr-2 h-4 w-4" />
          {loadingDevice ? "Загрузка..." : "Загрузить с ESP32"}
        </Button>
        <a href="/read">
          <Button variant="outline">Перейти к чтению</Button>
        </a>
      </div>
    );
  }

  return (
    <div className="space-y-6">
      <div className="flex justify-end">
        <Button variant="outline" onClick={handleLoadFromDevice} disabled={loadingDevice}>
          <RefreshCw className="mr-2 h-4 w-4" />
          {loadingDevice ? "Загрузка..." : "Обновить с ESP32"}
        </Button>
      </div>
      <div className="relative">
        <Search className="absolute left-3 top-1/2 h-4 w-4 -translate-y-1/2 text-muted-foreground" />
        <Input
          placeholder="Поиск по названию..."
          value={search}
          onChange={(e) => setSearch(e.target.value)}
          className="pl-9"
          data-virtual-keyboard
        />
      </div>

      {filteredKeys.length === 0 && (
        <div className="flex flex-col items-center justify-center py-16 text-center space-y-3 animate-in fade-in duration-500">
          <div className="flex h-12 w-12 items-center justify-center rounded-full bg-muted">
            <Search className="h-6 w-6 text-muted-foreground" />
          </div>
          <p className="text-base font-medium">Ничего не найдено</p>
          <p className="text-sm text-muted-foreground">
            Попробуйте изменить поисковый запрос
          </p>
          <Button variant="outline" size="sm" onClick={() => setSearch("")}>
            Сбросить поиск
          </Button>
        </div>
      )}

      <div className="grid gap-4">
        {filteredKeys.map((key) => {
          const ProtocolIcon = protocolIcons[key.protocol] ?? Fingerprint;
          const isSelected = selectedForEmulation === key.id;

          return (
            <Card
              key={key.id}
              className={`transition-colors ${
                isSelected ? "ring-2 ring-primary" : ""
              }`}
            >
              <CardContent className="p-5">
                <div className="flex items-start justify-between gap-4">
                  <div className="min-w-0 flex-1 space-y-3">
                    <div className="flex items-center gap-2">
                      <ProtocolIcon className="h-4 w-4 text-primary shrink-0" />
                      <h3 className="font-semibold truncate">{key.name}</h3>
                      {isSelected && (
                        <span className="inline-flex items-center gap-1 rounded-full bg-primary/10 px-2.5 py-0.5 text-[11px] font-medium text-primary shrink-0">
                          <Radio className="h-3 w-3" />
                          Эмулируется
                        </span>
                      )}
                    </div>

                    <div className="flex flex-wrap gap-x-6 gap-y-1 text-sm">
                      <span className="text-muted-foreground">
                        Протокол:{" "}
                        <span className="font-medium text-foreground">
                          {protocolLabels[key.protocol]}
                        </span>
                      </span>
                      <span className="text-muted-foreground">
                        ID:{" "}
                        <code className="font-mono text-foreground tracking-wider">
                          {key.keyId}
                        </code>
                      </span>
                      <span className="flex items-center gap-1 text-muted-foreground">
                        <Calendar className="h-3.5 w-3.5" />
                        {formatDate(key.createdAt)}
                      </span>
                    </div>
                  </div>

                  <div className="flex shrink-0 gap-1.5">
                    <Button
                      variant={isSelected ? "default" : "outline"}
                      size="sm"
                      onClick={() => handleSelectForEmulation(key.id)}
                      title="Выбрать для эмуляции"
                    >
                      <Radio
                        className={`h-4 w-4 ${isSelected ? "" : "mr-1.5"}`}
                      />
                      {isSelected ? "Выбран" : "Эмуляция"}
                    </Button>
                    <Button
                      variant="outline"
                      size="sm"
                      onClick={() => handleWrite(key.keyId, key.protocol)}
                      title="Записать на таблетку"
                    >
                      <PenLine className="mr-1.5 h-4 w-4" />
                      Записать
                    </Button>
                    <Button
                      variant="outline"
                      size="sm"
                      onClick={() => handleDelete(key.id)}
                      disabled={deleting === key.id}
                      title="Удалить ключ"
                      className="text-destructive hover:text-destructive"
                    >
                      <Trash2 className="h-4 w-4" />
                    </Button>
                  </div>
                </div>
              </CardContent>
            </Card>
          );
        })}
      </div>

      <p className="text-center text-xs text-muted-foreground">
        Всего ключей: {keys.length}
        {search.trim() && (
          <>
            {" · "}Найдено: {filteredKeys.length}
          </>
        )}
      </p>
    </div>
  );
}
