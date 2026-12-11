import { getAllKeys } from "@/lib/models";
import { isDatabaseAvailable } from "@/lib/db";
import { mockKeys } from "@/lib/mock-data";
import { KeyLibrary } from "@/components/key-library";

export default async function LibraryPage() {
  const keys = (await isDatabaseAvailable()) ? await getAllKeys() : mockKeys;

  return (
    <div className="container mx-auto px-4 py-12 animate-in fade-in slide-in-from-bottom-4 duration-500">
      <div className="mx-auto max-w-3xl">
        <div className="mb-8 space-y-2">
          <h1 className="text-3xl font-bold tracking-tight">
            Библиотека ключей
          </h1>
          <p className="text-muted-foreground">
            Все сохранённые ключи. Ищите по названию, удаляйте или выбирайте
            ключ для эмуляции.
          </p>
        </div>
        <KeyLibrary initialKeys={keys} />
      </div>
    </div>
  );
}
