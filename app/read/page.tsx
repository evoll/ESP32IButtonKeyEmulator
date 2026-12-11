import { KeyReader } from "@/components/key-reader";

export default function ReadPage() {
  return (
    <div className="container mx-auto px-4 py-12 animate-in fade-in slide-in-from-bottom-4 duration-500">
      <div className="mx-auto max-w-2xl">
        <div className="mb-8 space-y-2">
          <h1 className="text-3xl font-bold tracking-tight">Чтение ключа</h1>
          <p className="text-muted-foreground">
            Подключите iButton-ключ к контактам 1-Wire — устройство
            автоматически определит протокол и считает ID. Результат можно
            сохранить в библиотеку.
          </p>
        </div>
        <KeyReader />
      </div>
    </div>
  );
}
