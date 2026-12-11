import { NextResponse } from "next/server";
import { getAllKeys, deleteKey } from "@/lib/models";
import { isDatabaseAvailable } from "@/lib/db";
import { mockKeys } from "@/lib/mock-data";

export async function GET(
  _request: Request,
  { params }: { params: Promise<{ id: string }> }
) {
  const { id } = await params;

  const keys = (await isDatabaseAvailable()) ? await getAllKeys() : mockKeys;
  const key = keys.find((k) => k.id === id);

  if (!key) {
    return NextResponse.json({ error: "Ключ не найден" }, { status: 404 });
  }

  return NextResponse.json(key);
}

export async function DELETE(
  _request: Request,
  { params }: { params: Promise<{ id: string }> }
) {
  const { id } = await params;

  if (!(await isDatabaseAvailable())) {
    return NextResponse.json(
      { error: "База данных недоступна" },
      { status: 503 }
    );
  }

  await deleteKey(id);
  return NextResponse.json({ success: true });
}
