import { useEffect, useState } from "react";
import {
  Dialog,
  DialogBackdrop,
  DialogPanel,
  DialogTitle,
  Switch,
} from "@headlessui/react";
import { Menu, Play, Volume2, VolumeX, X } from "lucide-react";

interface HeaderProps {
  activeSection: string;
  soundOn: boolean;
  onToggleSound: () => void;
  onOpenTrailer: () => void;
  onNavigate: (id: string) => void;
}

const NAV_LINKS = [
  { id: "hero", label: "서막" },
  { id: "prologue", label: "서사" },
  { id: "world", label: "세계" },
  { id: "characters", label: "인물" },
  { id: "combat", label: "순례의 길" },
  { id: "media", label: "아카이브" },
];

export function Header({
  activeSection,
  soundOn,
  onToggleSound,
  onOpenTrailer,
  onNavigate,
}: HeaderProps) {
  const [scrolled, setScrolled] = useState(false);
  const [mobileOpen, setMobileOpen] = useState(false);

  useEffect(() => {
    const onScroll = () => setScrolled(window.scrollY > 40);
    onScroll();
    window.addEventListener("scroll", onScroll, { passive: true });
    return () => window.removeEventListener("scroll", onScroll);
  }, []);

  const handleNav = (id: string) => {
    setMobileOpen(false);
    onNavigate(id);
  };

  return (
    <>
      <header
        className={`fixed top-0 right-0 left-0 z-50 transition-all duration-500 ${
          scrolled
            ? "border-b border-[#c5a16e]/20 bg-[#070709]/82 backdrop-blur-md"
            : "border-b border-transparent bg-gradient-to-b from-[#070709]/85 via-[#070709]/35 to-transparent"
        }`}
      >
        <div className="mx-auto flex h-16 max-w-[1680px] items-center justify-between px-5 sm:h-[72px] lg:px-10">
          {/* Brand Crest */}
          <button
            type="button"
            onClick={() => handleNav("hero")}
            className="group flex cursor-pointer items-center gap-3 text-left"
          >
            <img
              src="./art/crest-emberfall.jpg"
              alt=""
              className="crest-mask h-9 w-9 object-contain transition-transform duration-500 group-hover:scale-105 sm:h-10 sm:w-10"
            />
            <div className="flex flex-col leading-none">
              <span className="font-serif-kr text-[15px] font-medium tracking-[0.16em] text-[#ede6d8] sm:text-base">
                잿불 수도원
              </span>
              <span className="font-display mt-1 text-[9px] tracking-[0.28em] text-[#c5a16e]/80 uppercase">
                Emberfall Abbey
              </span>
            </div>
          </button>

          {/* Desktop Navigation */}
          <nav
            aria-label="주요 섹션 이동"
            className="hidden items-center gap-1 md:flex lg:gap-2"
          >
            {NAV_LINKS.map((item) => {
              const isActive = activeSection === item.id;
              return (
                <button
                  key={item.id}
                  type="button"
                  aria-current={isActive ? "location" : undefined}
                  onClick={() => handleNav(item.id)}
                  className={`relative cursor-pointer px-3.5 py-2 text-[13px] tracking-[0.08em] transition-colors lg:px-4 ${
                    isActive
                      ? "font-medium text-[#fff4e0]"
                      : "text-[#a59d90] hover:text-[#ede6d8]"
                  }`}
                >
                  {item.label}
                  <span
                    className={`absolute right-3.5 bottom-1 left-3.5 h-[1px] bg-gradient-to-r from-transparent via-[#e07b39] to-transparent transition-opacity duration-300 ${
                      isActive ? "opacity-100" : "opacity-0"
                    }`}
                  />
                </button>
              );
            })}
          </nav>

          {/* Utility Controls */}
          <div className="flex items-center gap-2.5 sm:gap-3">
            <Switch
              checked={soundOn}
              onChange={onToggleSound}
              aria-label={soundOn ? "배경 사운드 끄기" : "배경 사운드 켜기"}
              className={`flex h-9 cursor-pointer items-center gap-2 rounded-sm border px-2.5 text-[11px] tracking-[0.12em] transition-all sm:px-3 ${
                soundOn
                  ? "border-[#e07b39]/60 bg-[#e07b39]/12 text-[#ffdfc0]"
                  : "border-[#c5a16e]/25 bg-[#0e0e12]/70 text-[#b7ae9f] hover:border-[#c5a16e]/55 hover:text-[#ede6d8]"
              }`}
            >
              {soundOn ? (
                <>
                  <Volume2 className="h-3.5 w-3.5 text-[#e07b39]" />
                  <span className="hidden h-3 items-end gap-[2px] sm:flex" aria-hidden="true">
                    <i className="sound-bar block h-full w-[2px] bg-[#e07b39]" style={{ animationDelay: "0s" }} />
                    <i className="sound-bar block h-2/3 w-[2px] bg-[#e07b39]" style={{ animationDelay: "0.2s" }} />
                    <i className="sound-bar block h-full w-[2px] bg-[#e07b39]" style={{ animationDelay: "0.35s" }} />
                  </span>
                </>
              ) : (
                <>
                  <VolumeX className="h-3.5 w-3.5" />
                  <span className="hidden sm:inline">SOUND</span>
                </>
              )}
            </Switch>

            <button
              type="button"
              onClick={onOpenTrailer}
              className="hidden h-9 cursor-pointer items-center gap-2 border border-[#c5a16e]/55 bg-[#c5a16e]/10 px-4 text-[12px] tracking-[0.12em] text-[#f5ebd6] transition-all hover:border-[#e07b39] hover:bg-[#e07b39]/22 sm:flex"
            >
              <Play className="h-3 w-3 fill-current" />
              <span>트레일러</span>
            </button>

            <button
              type="button"
              onClick={() => setMobileOpen(true)}
              aria-label="모바일 메뉴 열기"
              aria-expanded={mobileOpen}
              className="flex h-9 w-9 cursor-pointer items-center justify-center border border-[#c5a16e]/25 bg-[#0e0e12]/80 text-[#ede6d8] md:hidden"
            >
              <Menu className="h-4 w-4" />
            </button>
          </div>
        </div>
      </header>

      {/* Headless UI Accessible Mobile Navigation Drawer */}
      <Dialog
        open={mobileOpen}
        onClose={setMobileOpen}
        className="relative z-[80] md:hidden"
      >
        <DialogBackdrop
          transition
          className="fixed inset-0 bg-[#040406]/85 backdrop-blur-md transition duration-300 data-[closed]:opacity-0"
        />
        <div className="fixed inset-0 flex justify-end">
          <DialogPanel
            transition
            className="flex h-full w-full max-w-sm flex-col justify-between border-l border-[#c5a16e]/20 bg-[#070709]/98 px-8 pt-6 pb-10 transition duration-300 data-[closed]:translate-x-full"
          >
            <div>
              <div className="flex items-center justify-between border-b border-[#c5a16e]/20 pb-5">
                <DialogTitle className="font-serif-kr text-base tracking-[0.16em] text-[#ede6d8]">
                  잿불 수도원
                </DialogTitle>
                <button
                  type="button"
                  onClick={() => setMobileOpen(false)}
                  aria-label="모바일 메뉴 닫기"
                  className="flex h-9 w-9 cursor-pointer items-center justify-center border border-[#c5a16e]/30 text-[#ede6d8]"
                >
                  <X className="h-4 w-4" />
                </button>
              </div>

              <nav className="mt-4 flex flex-col gap-1">
                {NAV_LINKS.map((item, idx) => (
                  <button
                    key={item.id}
                    type="button"
                    onClick={() => handleNav(item.id)}
                    className={`flex cursor-pointer items-center justify-between border-b border-[#ede6d8]/8 py-4 text-left ${
                      activeSection === item.id ? "text-[#e07b39]" : "text-[#ede6d8]"
                    }`}
                  >
                    <span className="font-serif-kr text-xl tracking-[0.1em]">
                      {item.label}
                    </span>
                    <span className="font-display text-xs tracking-[0.2em] text-[#c5a16e]/70">
                      0{idx + 1}
                    </span>
                  </button>
                ))}
              </nav>
            </div>

            <div className="space-y-4">
              <button
                type="button"
                onClick={() => {
                  setMobileOpen(false);
                  onOpenTrailer();
                }}
                className="flex w-full cursor-pointer items-center justify-center gap-2 border border-[#e07b39]/70 bg-[#e07b39]/18 py-3.5 text-sm tracking-[0.16em] text-[#fff4e0]"
              >
                <Play className="h-3.5 w-3.5 fill-current" />
                <span>공식 실사 트레일러 재생</span>
              </button>
              <p className="font-display text-center text-[10px] tracking-[0.28em] text-[#706a61]">
                EMBERFALL ABBEY · PC / ANDROID
              </p>
            </div>
          </DialogPanel>
        </div>
      </Dialog>
    </>
  );
}
