import { NextRequest, NextResponse } from "next/server";
import { z } from "zod";
import { createKey, getAllKeys } from "@/lib/models";
import { isDatabaseAvailable } from "@/lib/db";
import { mockKeys } from "@/lib/mock-data";

const createKeySchema = z.object({
  name: z.string().min(1).max(200),
  protocol: z.enum(["DS1990A", "Cyfral", "Metakom"]),
  keyId: z.string().min(1).max(50),
});

export async function GET() {
  if (await isDatabaseAvailable()) {
    const keys = await getAllKeys();
    return NextResponse.json(keys);
  }
  return NextResponse.json(mockKeys);
}

export async function POST(request: NextRequest) {
  const parsed = createKeySchema.safeParse(await request.json());
  if (!parsed.success) {
    return NextResponse.json(
      { error: "Некорректные данные", details: parsed.error.flatten() },
      { status: 400 }
    );
  }

  if (!(await isDatabaseAvailable())) {
    return NextResponse.json(
      { error: "База данных недоступна" },
      { status: 503 }
    );
  }

  const key = await createKey({
    id: crypto.randomUUID(),
    name: parsed.data.name,
    protocol: parsed.data.protocol,
    keyId: parsed.data.keyId,
  });

  return NextResponse.json(key, { status: 201 });
}
