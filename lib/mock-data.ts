// Мок-данные для статического режима (без БД)
// Используются когда USE_DATABASE=false или БД недоступна

import { Service, IButtonKey } from "./models";

export const mockServices: Service[] = [
  {
    id: "mock-service-1",
    name: "API Gateway",
    description: "Шлюз для микросервисной архитектуры",
    status: "active",
    url: "https://api.example.com",
    createdAt: new Date("2024-01-15").toISOString(),
    updatedAt: new Date("2024-01-15").toISOString(),
  },
  {
    id: "mock-service-2",
    name: "Auth Service",
    description: "Сервис аутентификации и авторизации",
    status: "active",
    url: "https://auth.example.com",
    createdAt: new Date("2024-02-01").toISOString(),
    updatedAt: new Date("2024-02-01").toISOString(),
  },
  {
    id: "mock-service-3",
    name: "ML Pipeline",
    description: "Пайплайн для обработки данных с AI",
    status: "deploying",
    url: undefined,
    createdAt: new Date("2024-03-10").toISOString(),
    updatedAt: new Date("2024-03-10").toISOString(),
  },
];

export const mockKeys: IButtonKey[] = [
  {
    id: "mock-key-1",
    name: "Ключ от подъезда",
    protocol: "DS1990A",
    keyId: "C10000001234AB",
    createdAt: new Date("2025-07-15").toISOString(),
    updatedAt: new Date("2025-07-15").toISOString(),
  },
  {
    id: "mock-key-2",
    name: "Домофон офис",
    protocol: "Cyfral",
    keyId: "1A2B3C",
    createdAt: new Date("2025-07-20").toISOString(),
    updatedAt: new Date("2025-07-20").toISOString(),
  },
  {
    id: "mock-key-3",
    name: "Складской пропуск",
    protocol: "Metakom",
    keyId: "DEADBEEF",
    createdAt: new Date("2025-07-25").toISOString(),
    updatedAt: new Date("2025-07-25").toISOString(),
  },
];
