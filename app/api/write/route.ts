import { NextRequest, NextResponse } from "next/server";
import { z } from "zod";
import { isDatabaseAvailable } from "@/lib/db";

const writeKeySchema = z.object({
  keyId: z.string().min(1).max(50),
  protocol: z.enum(["DS1990A", "Cyfral", "Metakom"]),
});

export async function POST(request: NextRequest) {
  const parsed = writeKeySchema.safeParse(await request.json());
  if (!parsed.success) {
    return NextResponse.json(
      { error: "Некорректные данные", details: parsed.error.flatten() },
      { status: 400 }
    );
  }

  await new Promise((resolve) => setTimeout(resolve, 2000));

  if (!(await isDatabaseAvailable())) {
    return NextResponse.json({
      success: true,
      writtenKeyId: parsed.data.keyId,
      protocol: parsed.data.protocol,
    });
  }

  return NextResponse.json({
    success: true,
    writtenKeyId: parsed.data.keyId,
    protocol: parsed.data.protocol,
  });
}
