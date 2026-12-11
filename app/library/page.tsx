import { KeyLibrary } from "@/components/key-library";

export default function LibraryPage() {
  return (
    <div className="container mx-auto px-4 py-12 animate-in fade-in slide-in-from-bottom-4 duration-500">
      <div className="mx-auto max-w-3xl">
        <div className="mb-8 space-y-2">
          <h1 className="text-3xl font-bold tracking-tight">
            Библиотека ключей
          </h1>
          <p className="text-muted-foreground">
            Ключи, сохранённые в microSD-карте подключённого ESP32. Загрузите список с устройства, чтобы просматривать, удалять и выбирать ключи для эмуляции.
          </p>
        </div>
        <KeyLibrary initialKeys={[]} />
      </div>
    </div>
  );
}
