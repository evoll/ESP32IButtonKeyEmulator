import { NextResponse } from "next/server";

export async function GET() {
  const batteryData = {
    percentage: Math.floor(Math.random() * 41) + 60,
    isConnected: true,
    isCharging: false,
    timestamp: new Date().toISOString(),
  };

  return NextResponse.json(batteryData);
}
