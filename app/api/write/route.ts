import { NextResponse } from "next/server";

export async function POST() {
  // A successful HTTP response must only be returned after the physical device
  // confirms the write operation. The device bridge is not implemented here yet.
  return NextResponse.json(
    {
      success: false,
      error: "Устройство iButton не подключено. Запись через веб-приложение пока недоступна.",
      code: "DEVICE_NOT_CONNECTED",
    },
    { status: 503 }
  );
}
