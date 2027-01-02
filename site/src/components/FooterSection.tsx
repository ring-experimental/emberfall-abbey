import { useState } from "react";
import {
  Dialog,
  DialogBackdrop,
  DialogPanel,
  DialogTitle,
} from "@headlessui/react";
import { ArrowUp, Play, X } from "lucide-react";

interface FooterSectionProps {
  onOpenTrailer: () => void;
  onNavigate: (id: string) => void;
}

export function FooterSection({
  onOpenTrailer,
  onNavigate,
}: FooterSectionProps) {
  const [creditsOpen, setCreditsOpen] = useState(false);

  return (
    <footer
      id="site-footer"
      className="snap-footer relative overflow-hidden border-t border-[#c5a16e]/20 bg-[#050507]"
    >
      {/* Closing Emblem & Poetic Banner */}
      <div className="mx-auto flex max-w-[1440px] flex-col items-center px-6 py-24 text-center lg:px-14">
        <img
          src="./art/crest-emberfall.jpg"
          alt="잿불 수도원 문장"
          className="crest-mask animate-ember-pulse h-28 w-28 object-contain"
        />
        <p className="font-serif-kr text-metallic mt-7 text-2xl font-light tracking-[0.1em] sm:text-3xl">
          “창가에 등불을 하나 두었습니다. 이번에는 꺼뜨리지 않으려고요.”
        </p>
        <p className="font-display mt-4 text-[11px] tracking-[0.34em] text-[#8f877b] uppercase">
          Emberfall Abbey · PC / Android
        </p>

        <div className="mt-9 flex flex-wrap items-center justify-center gap-3.5">
          <button
            type="button"
            onClick={onOpenTrailer}
            className="flex cursor-pointer items-center gap-2.5 border border-[#e07b39]/80 bg-[#e07b39]/22 px-7 py-3 text-xs font-medium tracking-[0.16em] text-[#fff6e9] transition hover:bg-[#e07b39]/38"
          >
            <Play className="h-3.5 w-3.5 fill-current" />
            <span>공식 트레일러 다시 보기</span>
          </button>
          <button
            type="button"
            onClick={() => onNavigate("hero")}
            className="flex cursor-pointer items-center gap-2 border border-[#c5a16e]/35 bg-[#0e0e13] px-5 py-3 text-xs tracking-[0.14em] text-[#d5cdbe] transition hover:border-[#c5a16e]/75 hover:text-[#fff6e9]"
          >
            <ArrowUp className="h-3.5 w-3.5" />
            <span>처음으로</span>
          </button>
        </div>
      </div>

      {/* Bottom Legal Bar */}
      <div className="border-t border-[#ede6d8]/8 bg-[#040406] px-6 py-7 lg:px-14">
        <div className="mx-auto flex max-w-[1440px] flex-col items-center justify-between gap-4 text-center sm:flex-row sm:text-left">
          <div className="text-[11px] font-light tracking-[0.06em] text-[#7c756b]">
            © 2027 잿불 수도원 (Emberfall Abbey). All rights reserved.
          </div>
          <div className="flex items-center gap-5 text-[11px] text-[#9c9487]">
            <button
              type="button"
              onClick={() => setCreditsOpen(true)}
              className="cursor-pointer transition hover:text-[#e07b39]"
            >
              크레딧 및 라이선스
            </button>
            <span className="text-[#4a453f]">|</span>
            <span className="font-display tracking-[0.18em] text-[#706a61]">
              KO-KR
            </span>
          </div>
        </div>
      </div>

      {/* Headless UI Accessible Credits Modal */}
      <Dialog
        open={creditsOpen}
        onClose={setCreditsOpen}
        className="relative z-[95]"
      >
        <DialogBackdrop
          transition
          className="fixed inset-0 bg-[#040406]/90 backdrop-blur-md transition duration-200 data-[closed]:opacity-0"
        />
        <div className="fixed inset-0 flex items-center justify-center p-4">
          <DialogPanel
            transition
            className="gothic-frame max-h-[80vh] w-full max-w-2xl overflow-y-auto bg-[#09090d] p-6 transition duration-200 data-[closed]:scale-95 data-[closed]:opacity-0 sm:p-8"
          >
            <div className="flex items-center justify-between border-b border-[#c5a16e]/20 pb-4">
              <DialogTitle className="font-serif-kr text-xl text-[#fff5e4]">
                크레딧 및 라이선스
              </DialogTitle>
              <button
                type="button"
                onClick={() => setCreditsOpen(false)}
                aria-label="크레딧 닫기"
                className="flex h-8 w-8 cursor-pointer items-center justify-center border border-[#c5a16e]/30 text-[#ede6d8]"
              >
                <X className="h-4 w-4" />
              </button>
            </div>
            <div className="mt-5 space-y-5 text-xs leading-[1.85] text-[#b5ac9d]">
              <div>
                <h4 className="font-medium text-[#c5a16e]">엔진 및 제작</h4>
                <p>Unreal Engine · Blender · glTF Transform</p>
              </div>
              <div>
                <h4 className="font-medium text-[#c5a16e]">음악 및 사운드</h4>
                <p>
                  Scott Buckley (Memories Of Stone, Katabasis I, Juggernaut, The Summoning, Victor Lux,
                  Monomyth - The Fall, Light in Dark Places) · Kevin MacLeod (Virtutes Vocis) · CC-BY 4.0 / Freesound (FSD50K)
                </p>
              </div>
              <div>
                <h4 className="font-medium text-[#c5a16e]">건축 · 인물 스캔 및 텍스처</h4>
                <p>
                  Poly Haven (CC0) · ambientCG (CC0) · Objaverse / Sketchfab CC-BY 4.0 아티스트 일동 · Quixel Megascans / Fab
                </p>
              </div>
              <div>
                <h4 className="font-medium text-[#c5a16e]">글꼴</h4>
                <p>Gowun Batang · Noto Serif KR · Noto Sans KR · Cinzel (SIL OFL 1.1)</p>
              </div>
            </div>
          </DialogPanel>
        </div>
      </Dialog>
    </footer>
  );
}
