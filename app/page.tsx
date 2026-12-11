import Link from "next/link";
import { KeyRound, Radio, PenLine, Library, Settings } from "lucide-react";
import { Card } from "@/components/ui/card";
import { Badge } from "@/components/ui/badge";

const sections = [
  {
    id: "read",
    title: "Чтение",
    description:
      "Подключите iButton-ключ к контактам 1-Wire — устройство автоматически определит протокол и считает ID.",
    icon: KeyRound,
    status: "available" as const,
  },
  {
    id: "emulate",
    title: "Эмуляция",
    description:
      "Выберите ключ из библиотеки и эмулируйте его на контактах 1-Wire для открытия считывателя.",
    icon: Radio,
    status: "available" as const,
  },
  {
    id: "write",
    title: "Запись",
    description:
      "Скопируйте ID считанного ключа на чистую перезаписываемую таблетку iButton.",
    icon: PenLine,
    status: "available" as const,
  },
  {
    id: "library",
    title: "Библиотека",
    description:
      "Храните считанные ключи с названиями, ищите по имени и управляйте коллекцией.",
    icon: Library,
    status: "available" as const,
  },
  {
    id: "settings",
    title: "Настройки",
    description:
      "Управляйте отображением элементов интерфейса: индикатор батареи, строка поиска, экранная клавиатура.",
    icon: Settings,
    status: "available" as const,
  },
];

export default function HomePage() {
  return (
    <div className="flex flex-col">
      <section className="gradient-hero-vibrant pattern-grid">
        <div className="container mx-auto px-4 py-20 sm:py-28 text-center space-y-6 animate-in fade-in slide-in-from-bottom-4 duration-700">
          <div className="inline-flex items-center gap-2 rounded-full border bg-background/80 px-4 py-1.5 text-xs font-medium text-muted-foreground backdrop-blur-sm">
            <span className="relative flex h-2 w-2">
              <span className="absolute inline-flex h-full w-full animate-ping rounded-full bg-emerald-400 opacity-75" />
              <span className="relative inline-flex h-2 w-2 rounded-full bg-emerald-500" />
            </span>
            Устройство подключено
          </div>
          <h1 className="text-4xl font-bold tracking-tight sm:text-5xl lg:text-6xl">
            Универсальный инструмент
            <br />
            <span className="text-primary">для работы с iButton</span>
          </h1>
          <p className="mx-auto max-w-2xl text-lg text-muted-foreground">
            Читайте, эмулируйте и копируйте ключи форматов DS1990A, Cyfral и
            Metakom через веб-интерфейс на ESP32.
          </p>
        </div>
      </section>

      <section className="container mx-auto px-4 -mt-8 pb-20">
        <div className="grid gap-4 sm:grid-cols-2 lg:grid-cols-5">
          {sections.map((section) => {
            const Icon = section.icon;
            const card = (
              <Card
                key={section.id}
                className="card-hover relative overflow-hidden p-6 h-full"
              >
                <div className="mb-4 flex items-center justify-between">
                  <div className="flex h-10 w-10 items-center justify-center rounded-xl bg-primary/10 text-primary">
                    <Icon className="h-5 w-5" />
                  </div>
                  {section.status === "available" && (
                    <Badge
                      variant="default"
                      className="bg-emerald-100 text-emerald-700 hover:bg-emerald-100 text-[10px]"
                    >
                      Готово
                    </Badge>
                  )}
                </div>
                <h3 className="mb-1.5 text-lg font-semibold">
                  {section.title}
                </h3>
                <p className="text-sm leading-relaxed text-muted-foreground">
                  {section.description}
                </p>
              </Card>
            );

            if (section.status === "available") {
              return (
                <Link
                  key={section.id}
                  href={`/${section.id}`}
                  className="block h-full"
                >
                  {card}
                </Link>
              );
            }

            return card;
          })}
        </div>
      </section>

      <section className="border-t bg-muted/30">
        <div className="container mx-auto px-4 py-16 text-center space-y-4">
          <h2 className="text-2xl font-semibold tracking-tight">
            Поддерживаемые форматы
          </h2>
          <div className="flex flex-wrap justify-center gap-3">
            {["DS1990A (Dallas)", "Cyfral (DC)", "Metakom (TM)"].map(
              (format) => (
                <div
                  key={format}
                  className="rounded-full border bg-background px-4 py-2 text-sm font-medium"
                >
                  {format}
                </div>
              )
            )}
          </div>
        </div>
      </section>
    </div>
  );
}
