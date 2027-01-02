import { useEffect, useRef } from "react";

interface UseFullpageSnapOptions {
  sectionIds: string[];
  disabled?: boolean;
  onActiveChange?: (id: string) => void;
}

/**
 * AAA full-section wheel & keyboard snap controller:
 * - On viewport-sized sections, a single wheel flick glides smoothly to the next/prev section.
 * - On sections taller than the viewport (e.g. Media archive or small laptop screens),
 *   scrolling moves naturally inside the section and snaps cleanly once at its top/bottom edge.
 * - Automatically yields when a Headless UI Dialog is open or inside interactive focus controls.
 */
export function useFullpageSnap({
  sectionIds,
  disabled = false,
  onActiveChange,
}: UseFullpageSnapOptions) {
  const lockedUntilRef = useRef(0);

  useEffect(() => {
    if (disabled) return;

    const getTargets = () => {
      const els: HTMLElement[] = [];
      for (const id of sectionIds) {
        const el = document.getElementById(id);
        if (el) els.push(el);
      }
      const footer = document.getElementById("site-footer");
      if (footer) els.push(footer);
      return els;
    };

    const getDocTop = (el: HTMLElement) =>
      Math.round(el.getBoundingClientRect().top + window.scrollY);

    const getCurrentIndex = (els: HTMLElement[]) => {
      const probeY = window.scrollY + window.innerHeight * 0.35;
      let idx = 0;
      for (let i = 0; i < els.length; i++) {
        if (getDocTop(els[i]) <= probeY) {
          idx = i;
        }
      }
      return idx;
    };

    const scrollToTarget = (el: HTMLElement) => {
      const reduced = window.matchMedia(
        "(prefers-reduced-motion: reduce)"
      ).matches;
      lockedUntilRef.current = performance.now() + 620;
      window.scrollTo({
        top: getDocTop(el),
        behavior: reduced ? "auto" : "smooth",
      });
      if (el.id && el.id !== "site-footer" && onActiveChange) {
        onActiveChange(el.id);
      }
    };

    const onWheel = (e: WheelEvent) => {
      // Ignore tiny trackpad noise or pinch-zoom
      if (e.ctrlKey || Math.abs(e.deltaY) < 12) return;

      // Never hijack scrolling inside a modal dialog or mobile drawer
      const target = e.target as HTMLElement | null;
      if (target?.closest('[role="dialog"]')) return;
      if (document.querySelector('[role="dialog"]')) return;

      // Skip on narrow mobile screens where native touch scroll is expected
      if (window.innerWidth < 768) return;

      const now = performance.now();
      if (now < lockedUntilRef.current) {
        e.preventDefault();
        return;
      }

      const els = getTargets();
      if (els.length === 0) return;

      const idx = getCurrentIndex(els);
      const current = els[idx];
      const dir = e.deltaY > 0 ? 1 : -1;

      const vh = window.innerHeight;
      const scrollY = window.scrollY;
      const secTop = getDocTop(current);
      const secBottom = secTop + current.offsetHeight;
      const edgeTolerance = 24;

      // If current section is significantly taller than the viewport,
      // allow free scrolling inside it until the user hits its top or bottom boundary.
      const isTall = current.offsetHeight > vh + 120;
      if (isTall) {
        if (dir > 0 && scrollY + vh < secBottom - edgeTolerance) {
          return;
        }
        if (dir < 0 && scrollY > secTop + edgeTolerance) {
          return;
        }
      }

      const nextIdx = Math.max(0, Math.min(els.length - 1, idx + dir));
      if (nextIdx === idx) return;

      e.preventDefault();
      scrollToTarget(els[nextIdx]);
    };

    const onKeyDown = (e: KeyboardEvent) => {
      if (e.key !== "PageDown" && e.key !== "PageUp") return;
      if (document.querySelector('[role="dialog"]')) return;
      if (window.innerWidth < 768) return;

      const now = performance.now();
      if (now < lockedUntilRef.current) {
        e.preventDefault();
        return;
      }

      const els = getTargets();
      if (els.length === 0) return;
      const idx = getCurrentIndex(els);
      const dir = e.key === "PageDown" ? 1 : -1;
      const nextIdx = Math.max(0, Math.min(els.length - 1, idx + dir));
      if (nextIdx === idx) return;

      e.preventDefault();
      scrollToTarget(els[nextIdx]);
    };

    window.addEventListener("wheel", onWheel, { passive: false });
    window.addEventListener("keydown", onKeyDown);
    return () => {
      window.removeEventListener("wheel", onWheel);
      window.removeEventListener("keydown", onKeyDown);
    };
  }, [sectionIds, disabled, onActiveChange]);
}
