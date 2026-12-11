import { NextResponse } from "next/server";
import { getRecentKeys } from "@/lib/models";
import { isDatabaseAvailable } from "@/lib/db";
import { mockKeys } from "@/lib/mock-data";

export async function GET() {
  if (await isDatabaseAvailable()) {
    const keys = await getRecentKeys(3);
    return NextResponse.json(keys);
  }

  const recent = [...mockKeys]
    .sort(
      (a, b) =>
        new Date(b.createdAt).getTime() - new Date(a.createdAt).getTime()
    )
    .slice(0, 3);
  return NextResponse.json(recent);
}
