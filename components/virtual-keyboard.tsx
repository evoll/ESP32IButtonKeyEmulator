"use client";

import { useCallback, useEffect, useRef, useState } from "react";
import { useSettings } from "@/lib/settings-context";
import { Globe, DeleteIcon, ArrowLeftFromLine } from "lucide-react";

type Lang = "en" | "ru";

const NUMBERS = ["1", "2", "3", "4", "5", "6", "7", "8", "9", "0"];

const KEYS: Record<Lang, string[][]> = {
  en: [
    ["q", "w", "e", "r", "t", "y", "u", "i", "o", "p"],
    ["a", "s", "d", "f", "g", "h", "j", "k", "l"],
    ["z", "x", "c", "v", "b", "n", "m"],
  ],
  ru: [
    ["й", "ц", "у", "к", "е", "н", "г", "ш", "щ", "з", "х", "ъ"],
    ["ф", "ы", "в", "а", "п", "р", "о", "л", "д", "ж", "э"],
    ["я", "ч", "с", "м", "и", "т", "ь", "б", "ю"],
  ],
};

function getFocusedInput(): HTMLInputElement | HTMLTextAreaElement | null {
  const el = document.activeElement;
  if (
    el &&
    (el instanceof HTMLInputElement || el instanceof HTMLTextAreaElement) &&
    el.hasAttribute("data-virtual-keyboard")
  ) {
    return el;
  }
  return null;
}

export function VirtualKeyboard() {
  const { settings } = useSettings();
  const [visible, setVisible] = useState(false);
  const [lang, setLang] = useState<Lang>("en");
  const [shift, setShift] = useState(false);
  const keyboardRef = useRef<HTMLDivElement>(null);

  useEffect(() => {
    if (!settings.virtualKeyboard) {
      return;
    }

    const handleFocusIn = (e: FocusEvent) => {
      const target = e.target as HTMLElement;
      if (target.hasAttribute("data-virtual-keyboard")) {
        setVisible(true);
      }
    };

    const handleFocusOut = (e: FocusEvent) => {
      const target = e.target as HTMLElement;
      const relatedTarget = e.relatedTarget as HTMLElement | null;
      if (!target.hasAttribute("data-virtual-keyboard")) return;
      if (relatedTarget?.hasAttribute("data-virtual-keyboard")) return;
      if (relatedTarget && keyboardRef.current?.contains(relatedTarget)) return;
      setVisible(false);
    };

    const handleKeyDown = (e: KeyboardEvent) => {
      if (e.key === "Escape") {
        setVisible(false);
        getFocusedInput()?.blur();
      }
    };

    document.addEventListener("focusin", handleFocusIn);
    document.addEventListener("focusout", handleFocusOut);
    document.addEventListener("keydown", handleKeyDown);

    return () => {
      document.removeEventListener("focusin", handleFocusIn);
      document.removeEventListener("focusout", handleFocusOut);
      document.removeEventListener("keydown", handleKeyDown);
    };
  }, [settings.virtualKeyboard]);

  useEffect(() => {
    if (visible) {
      document.body.dataset.vk = "true";
    } else {
      delete document.body.dataset.vk;
    }
  }, [visible]);

  useEffect(() => {
    if (!settings.virtualKeyboard) {
      /* eslint-disable-next-line react-hooks/set-state-in-effect */
      setVisible(false);
    }
  }, [settings.virtualKeyboard]);

  const insertText = useCallback((text: string) => {
    const el = getFocusedInput();
    if (!el) return;

    const start = el.selectionStart ?? el.value.length;
    const end = el.selectionEnd ?? el.value.length;
    const newValue = el.value.slice(0, start) + text + el.value.slice(end);
    el.value = newValue;

    const newCursor = start + text.length;
    el.setSelectionRange(newCursor, newCursor);
    el.dispatchEvent(new Event("input", { bubbles: true }));
    el.focus();
  }, []);

  const handleBackspace = useCallback(() => {
    const el = getFocusedInput();
    if (!el) return;

    const start = el.selectionStart ?? el.value.length;
    const end = el.selectionEnd ?? el.value.length;

    if (start !== end) {
      el.value = el.value.slice(0, start) + el.value.slice(end);
      el.setSelectionRange(start, start);
    } else if (start > 0) {
      el.value = el.value.slice(0, start - 1) + el.value.slice(start);
      el.setSelectionRange(start - 1, start - 1);
    }

    el.dispatchEvent(new Event("input", { bubbles: true }));
    el.focus();
  }, []);

  const handleChar = useCallback(
    (char: string) => {
      insertText(shift ? char.toUpperCase() : char);
      setShift(false);
    },
    [insertText, shift]
  );

  const toggleLang = useCallback(() => {
    setLang((prev) => (prev === "en" ? "ru" : "en"));
  }, []);

  const handleClose = useCallback(() => {
    setVisible(false);
    getFocusedInput()?.blur();
  }, []);

  if (!visible) return null;

  const currentKeys = KEYS[lang];

  return (
    <div
      ref={keyboardRef}
      className="fixed bottom-0 left-0 right-0 z-[60] bg-background border-t border-border shadow-xl animate-in slide-in-from-bottom duration-200"
      onMouseDown={(e) => e.stopPropagation()}
    >
      <div className="mx-auto max-w-md px-2 py-2 space-y-1">
        <div className="flex justify-center gap-1">
          {NUMBERS.map((n) => (
            <KeyButton key={n} label={n} onPress={() => handleChar(n)} />
          ))}
        </div>

        {currentKeys.map((row, ri) => (
          <div key={ri} className="flex justify-center gap-1">
            {ri === 1 && (
              <KeyButton
                label="⇧"
                active={shift}
                onPress={() => setShift((s) => !s)}
              />
            )}
            {row.map((letter) => (
              <KeyButton
                key={letter}
                label={shift ? letter.toUpperCase() : letter}
                onPress={() => handleChar(letter)}
              />
            ))}
            {ri === 1 && (
              <KeyButton label="⌫" onPress={handleBackspace} wide>
                <DeleteIcon className="h-4 w-4" />
              </KeyButton>
            )}
            {ri === 2 && (
              <KeyButton
                label="⇧"
                active={shift}
                onPress={() => setShift((s) => !s)}
              />
            )}
          </div>
        ))}

        <div className="flex justify-center gap-1 pt-0.5">
          <KeyButton
            label={lang === "en" ? "EN" : "RU"}
            onPress={toggleLang}
            wide
          >
            <Globe className="h-3.5 w-3.5" />
            <span className="text-xs font-medium">
              {lang === "en" ? "EN" : "RU"}
            </span>
          </KeyButton>
          <KeyButton label="space" onPress={() => insertText(" ")} wide>
            <span className="text-xs">Пробел</span>
          </KeyButton>
          <KeyButton label="close" onPress={handleClose} wide>
            <ArrowLeftFromLine className="h-3.5 w-3.5" />
            <span className="text-xs">Закрыть</span>
          </KeyButton>
        </div>
      </div>
    </div>
  );
}

function KeyButton({
  label,
  active,
  wide,
  children,
  onPress,
}: {
  label: string;
  active?: boolean;
  wide?: boolean;
  children?: React.ReactNode;
  onPress: () => void;
}) {
  return (
    <button
      type="button"
      onMouseDown={(e) => {
        e.preventDefault();
        onPress();
      }}
      onTouchStart={(e) => {
        e.preventDefault();
        onPress();
      }}
      className={`
        flex items-center justify-center rounded-lg text-sm font-medium
        transition-colors active:scale-95
        ${
          active
            ? "bg-primary text-primary-foreground"
            : "bg-muted hover:bg-accent text-foreground"
        }
        ${wide ? "min-w-[3rem] px-2" : "h-8 w-7 sm:h-9 sm:w-8"}
        gap-1 select-none text-sm
      `}
    >
      {children ?? label}
    </button>
  );
}
