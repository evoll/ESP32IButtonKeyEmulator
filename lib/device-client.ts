const SETTINGS_STORAGE_KEY = "settings";
export const DEFAULT_DEVICE_BASE_URL = "http://192.168.4.1";

interface StoredDeviceSettings {
  deviceBaseUrl?: unknown;
}

export function getDeviceBaseUrl(): string {
  if (typeof window === "undefined") return DEFAULT_DEVICE_BASE_URL;

  try {
    const raw = window.localStorage.getItem(SETTINGS_STORAGE_KEY);
    if (!raw) return DEFAULT_DEVICE_BASE_URL;

    const settings = JSON.parse(raw) as StoredDeviceSettings;
    if (typeof settings.deviceBaseUrl !== "string") {
      return DEFAULT_DEVICE_BASE_URL;
    }

    const value = settings.deviceBaseUrl.trim();
    if (!value) return DEFAULT_DEVICE_BASE_URL;

    const parsed = new URL(value);
    if (parsed.protocol !== "http:" && parsed.protocol !== "https:") {
      return DEFAULT_DEVICE_BASE_URL;
    }

    return parsed.origin;
  } catch {
    return DEFAULT_DEVICE_BASE_URL;
  }
}

/**
 * Calls the ESP32's HTTP API directly from the browser.
 *
 * Chrome's Local Network Access permission is requested by the browser when
 * an HTTPS web app contacts the private ESP32 address. Keep the first call
 * behind a user gesture (for example, the Connect or Read button).
 */
export function deviceFetch(
  path: string,
  init: RequestInit = {}
): Promise<Response> {
  const baseUrl = getDeviceBaseUrl();
  const normalizedPath = path.startsWith("/") ? path : `/${path}`;

  const requestInit = {
    ...init,
    mode: "cors",
    cache: "no-store",
    credentials: "omit",
    targetAddressSpace: "local",
  } as RequestInit & { targetAddressSpace: "local" };

  return fetch(`${baseUrl}${normalizedPath}`, requestInit).then((response) => {
    if (response.ok && typeof window !== "undefined") {
      window.localStorage.setItem("deviceAccessEnabled", "true");
    }
    return response;
  });
}
