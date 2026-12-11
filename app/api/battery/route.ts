import { NextResponse } from "next/server";

export async function GET() {
  // The Next.js server has no verified connection to a specific ESP32 device.
  // Never synthesize battery readings: the UI treats this response as disconnected.
  return NextResponse.json({
    isConnected: false,
    timestamp: new Date().toISOString(),
  });
}
