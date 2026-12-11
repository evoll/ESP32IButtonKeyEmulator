import { KeyWriter } from "@/components/key-writer";
import type { KeyProtocol } from "@/lib/models";

export default async function WritePage({
  searchParams,
}: {
  searchParams: Promise<{ id?: string; protocol?: string }>;
}) {
  const { id, protocol } = await searchParams;
  const initialProtocol =
    protocol === "DS1990A" || protocol === "Cyfral" || protocol === "Metakom"
      ? (protocol as KeyProtocol)
      : undefined;

  return (
    <div className="container mx-auto px-4 py-12 animate-in fade-in slide-in-from-bottom-4 duration-500">
      <div className="mx-auto max-w-2xl">
        <div className="mb-8 space-y-2">
          <h1 className="text-3xl font-bold tracking-tight">Запись ключа</h1>
          <p className="text-muted-foreground">
            Скопируйте ID считанного ключа на чистую перезаписываемую таблетку
            iButton. Поддерживаются все три формата: DS1990A, Cyfral и Metakom.
          </p>
        </div>
        <KeyWriter initialKeyId={id} initialProtocol={initialProtocol} />
      </div>
    </div>
  );
}
