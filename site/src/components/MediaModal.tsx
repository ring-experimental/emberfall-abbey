import { useEffect } from "react";
import {
  Dialog,
  DialogBackdrop,
  DialogPanel,
  DialogTitle,
} from "@headlessui/react";
import { ChevronLeft, ChevronRight, X } from "lucide-react";
import type { MediaItem } from "../data/mediaData";

interface MediaModalProps {
  item: MediaItem | null;
  onClose: () => void;
  onPrev: () => void;
  onNext: () => void;
}

export function MediaModal({ item, onClose, onPrev, onNext }: MediaModalProps) {
  useEffect(() => {
    if (!item) return;
    const onKey = (e: KeyboardEvent) => {
      if (e.key === "ArrowLeft") onPrev();
      if (e.key === "ArrowRight") onNext();
    };
    window.addEventListener("keydown", onKey);
    return () => window.removeEventListener("keydown", onKey);
  }, [item, onPrev, onNext]);

  return (
    <Dialog
      open={Boolean(item)}
      onClose={onClose}
      className="relative z-[90]"
    >
      <DialogBackdrop
        transition
        className="fixed inset-0 bg-[#040406]/92 backdrop-blur-md transition duration-200 data-[closed]:opacity-0"
      />

      <div className="fixed inset-0 flex items-center justify-center p-4 sm:p-8">
        {item && (
          <DialogPanel
            transition
            className="gothic-frame relative w-full max-w-5xl overflow-hidden bg-[#09090d] shadow-[0_32px_96px_rgba(0,0,0,0.9)] transition duration-200 data-[closed]:scale-95 data-[closed]:opacity-0"
          >
            {/* Top Modal Header */}
            <div className="flex items-center justify-between border-b border-[#c5a16e]/20 px-5 py-3.5 sm:px-6">
              <div className="flex items-center gap-3">
                <span className="border border-[#e07b39]/60 bg-[#e07b39]/15 px-2 py-0.5 text-[10px] tracking-[0.18em] text-[#ffcaa0]">
                  {item.badge}
                </span>
                <span className="hidden text-xs text-[#8f877b] sm:inline">
                  {item.subtitle}
                </span>
              </div>
              <button
                type="button"
                onClick={onClose}
                aria-label="모달 닫기"
                className="flex h-8 w-8 cursor-pointer items-center justify-center border border-[#c5a16e]/30 text-[#ede6d8] transition hover:border-[#e07b39] hover:text-white"
              >
                <X className="h-4 w-4" />
              </button>
            </div>

            {/* Media Viewport */}
            <div className="relative bg-black">
              {item.type === "video" ? (
                <video
                  key={item.id}
                  src={item.src}
                  poster={item.poster}
                  controls
                  autoPlay
                  playsInline
                  className="max-h-[68vh] w-full object-contain"
                />
              ) : (
                <img
                  src={item.src}
                  alt={item.title}
                  className="max-h-[68vh] w-full object-contain"
                />
              )}

              {/* Prev / Next Navigation Buttons */}
              <button
                type="button"
                onClick={onPrev}
                aria-label="이전 미디어"
                className="absolute top-1/2 left-3 flex h-10 w-10 -translate-y-1/2 cursor-pointer items-center justify-center border border-[#c5a16e]/40 bg-[#070709]/75 text-[#fff4e0] backdrop-blur-sm transition hover:border-[#e07b39]"
              >
                <ChevronLeft className="h-5 w-5" />
              </button>
              <button
                type="button"
                onClick={onNext}
                aria-label="다음 미디어"
                className="absolute top-1/2 right-3 flex h-10 w-10 -translate-y-1/2 cursor-pointer items-center justify-center border border-[#c5a16e]/40 bg-[#070709]/75 text-[#fff4e0] backdrop-blur-sm transition hover:border-[#e07b39]"
              >
                <ChevronRight className="h-5 w-5" />
              </button>
            </div>

            {/* Caption Bar */}
            <div className="border-t border-[#c5a16e]/16 px-5 py-4 sm:px-6">
              <DialogTitle className="font-serif-kr text-lg font-medium text-[#fff5e4]">
                {item.title}
              </DialogTitle>
              <p className="mt-1.5 text-xs leading-[1.75] font-light text-[#b5ac9d]">
                {item.description}
              </p>
            </div>
          </DialogPanel>
        )}
      </div>
    </Dialog>
  );
}
