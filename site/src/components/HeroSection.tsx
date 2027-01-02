import { useEffect, useRef, useState } from "react";
import { Switch } from "@headlessui/react";
import { ChevronDown, Film, Image as ImageIcon, Play, Volume2, VolumeX } from "lucide-react";
import { STAGES, type StageEntry } from "../data/worldData";

interface HeroSectionProps {
  soundOn: boolean;
  onToggleSound: () => void;
  onOpenTrailer: () => void;
  onSelectStage: (stageId: StageEntry["id"]) => void;
  onNavigate: (id: string) => void;
}

export function HeroSection({
  soundOn,
  onToggleSound,
  onOpenTrailer,
  onSelectStage,
  onNavigate,
}: HeroSectionProps) {
  const videoRef = useRef<HTMLVideoElement | null>(null);
  const [useStaticArt, setUseStaticArt] = useState(false);

  useEffect(() => {
    const v = videoRef.current;
    if (!v) return;
    v.muted = !soundOn;
    if (soundOn) {
      v.play().catch(() => {});
    }
  }, [soundOn]);

  return (
    <section
      id="hero"
      className="snap-section relative flex min-h-[100svh] w-full flex-col justify-between overflow-hidden bg-[#070709]"
    >
      {/* Background Video or Clean Key Visual */}
      <div className="absolute inset-0 z-0">
        {useStaticArt ? (
          <img
            src="./art/hero-abbey-clean.jpg"
            alt="잿불 수도원 공식 키 비주얼"
            className="animate-ken-burns h-full w-full object-cover object-[62%_center]"
          />
        ) : (
          <video
            ref={videoRef}
            src="./videos/trailer-realistic.mp4"
            poster="./art/hero-abbey-clean.jpg"
            autoPlay
            loop
            muted={!soundOn}
            playsInline
            preload="auto"
            className="h-full w-full object-cover object-center opacity-90"
          />
        )}

        <div className="absolute inset-0 bg-gradient-to-r from-[#070709]/92 via-[#070709]/56 to-[#070709]/24" />
        <div className="absolute inset-0 bg-gradient-to-t from-[#070709] via-transparent to-[#070709]/68" />
        <div className="bg-vignette absolute inset-0" />
      </div>

      <div className="h-20 shrink-0" />

      {/* Main Left-Anchored Editorial Title Lockup */}
      <div className="relative z-30 mx-auto flex w-full max-w-[1680px] flex-1 items-center px-6 py-10 sm:px-10 lg:px-16">
        <div className="max-w-2xl">
          <div className="animate-fade-up flex items-center gap-3">
            <span className="h-[1px] w-8 bg-[#e07b39]" />
            <span className="font-display text-[11px] tracking-[0.34em] text-[#d6b685] uppercase sm:text-xs">
              Dark Fantasy Action RPG
            </span>
          </div>

          <div
            className="animate-fade-up mt-6 flex items-center gap-5"
            style={{ animationDelay: "100ms" }}
          >
            <img
              src="./art/crest-emberfall.jpg"
              alt="잿불 수도원 공식 문장"
              className="crest-mask hidden h-20 w-20 shrink-0 object-contain sm:block lg:h-24 lg:w-24"
            />
            <div>
              <h1 className="font-serif-kr text-metallic text-ember-glow text-5xl font-semibold tracking-[0.14em] sm:text-6xl lg:text-[78px] lg:leading-[1.06]">
                잿불 수도원
              </h1>
              <p className="font-display mt-2 text-sm tracking-[0.42em] text-[#c5a16e]/90 uppercase sm:text-base">
                Emberfall Abbey
              </p>
            </div>
          </div>

          <p
            className="font-serif-kr animate-fade-up mt-7 max-w-lg text-base leading-[1.95] font-light text-[#e5dccb]/90 sm:text-lg"
            style={{ animationDelay: "200ms" }}
          >
            불이 꺼지던 밤, 석상이 일어나 걸었다.
            <br />
            재가 된 해안에서, 꺼진 불의 노래가 다시 시작된다.
          </p>

          <div
            className="animate-fade-up mt-9 flex flex-wrap items-center gap-3.5"
            style={{ animationDelay: "290ms" }}
          >
            <button
              type="button"
              onClick={onOpenTrailer}
              className="group relative flex cursor-pointer items-center gap-3 overflow-hidden border border-[#e07b39]/80 bg-[#e07b39]/22 px-7 py-3.5 text-sm font-medium tracking-[0.14em] text-[#fff6e9] backdrop-blur-sm transition-all duration-300 hover:border-[#ffb37d] hover:bg-[#e07b39]/38 hover:shadow-[0_0_32px_rgba(224,123,57,0.38)]"
            >
              <Play className="h-4 w-4 fill-current transition-transform group-hover:scale-110" />
              <span>공식 트레일러 감상</span>
            </button>

            <button
              type="button"
              onClick={() => onNavigate("prologue")}
              className="flex cursor-pointer items-center gap-2.5 border border-[#c5a16e]/40 bg-[#0d0d11]/65 px-6 py-3.5 text-sm tracking-[0.14em] text-[#e7decb] backdrop-blur-sm transition-all duration-300 hover:border-[#c5a16e]/80 hover:bg-[#191714]/80"
            >
              <span>순례를 시작하다</span>
            </button>
          </div>

          {/* Accessible Switches for Ambience & Visual Mode */}
          <div
            className="animate-fade-up mt-8 flex flex-wrap items-center gap-2.5"
            style={{ animationDelay: "360ms" }}
          >
            <Switch
              checked={soundOn}
              onChange={onToggleSound}
              className="flex cursor-pointer items-center gap-2 border border-[#ede6d8]/15 bg-[#0a0a0d]/65 px-3 py-1.5 text-[11px] tracking-[0.12em] text-[#c7bfb0] backdrop-blur-sm transition hover:border-[#e07b39]/60 hover:text-[#fff3e2] data-[checked]:border-[#e07b39]/65 data-[checked]:text-[#ffdfc0]"
            >
              {soundOn ? (
                <Volume2 className="h-3.5 w-3.5 text-[#e07b39]" />
              ) : (
                <VolumeX className="h-3.5 w-3.5" />
              )}
              <span>{soundOn ? "배경 소리 켜짐" : "배경 소리 켜기"}</span>
            </Switch>

            <Switch
              checked={useStaticArt}
              onChange={setUseStaticArt}
              className="flex cursor-pointer items-center gap-2 border border-[#ede6d8]/15 bg-[#0a0a0d]/65 px-3 py-1.5 text-[11px] tracking-[0.12em] text-[#c7bfb0] backdrop-blur-sm transition hover:border-[#c5a16e]/60 hover:text-[#fff3e2] data-[checked]:border-[#c5a16e]/70 data-[checked]:text-[#fff4e0]"
            >
              {useStaticArt ? (
                <Film className="h-3.5 w-3.5 text-[#c5a16e]" />
              ) : (
                <ImageIcon className="h-3.5 w-3.5 text-[#c5a16e]" />
              )}
              <span>{useStaticArt ? "영상 배경으로 전환" : "키 비주얼로 보기"}</span>
            </Switch>
          </div>
        </div>
      </div>

      {/* Bottom Whisper Rail + Scroll Cue */}
      <div className="relative z-30 border-t border-[#c5a16e]/16 bg-[#070709]/68 backdrop-blur-md">
        <div className="mx-auto flex max-w-[1680px] flex-col gap-3 px-6 py-3.5 sm:flex-row sm:items-center sm:justify-between lg:px-16">
          <div className="flex flex-wrap items-center gap-1.5 sm:gap-2">
            {STAGES.map((stage) => (
              <button
                key={stage.id}
                type="button"
                onClick={() => onSelectStage(stage.id)}
                className="group flex cursor-pointer items-center gap-2 border border-transparent px-2.5 py-1.5 text-left transition-all hover:border-[#c5a16e]/35 hover:bg-[#16151a]/80 sm:px-3"
              >
                <span
                  className="font-display text-[11px] tracking-[0.16em]"
                  style={{ color: stage.accentHex }}
                >
                  {stage.roman}
                </span>
                <span className="font-serif-kr text-xs tracking-[0.06em] text-[#c7bfb0] transition-colors group-hover:text-[#fff4e0]">
                  {stage.title}
                </span>
              </button>
            ))}
          </div>

          <div className="flex items-center justify-between gap-6 sm:justify-end">
            <div className="hidden items-center gap-2.5 text-[10px] tracking-[0.22em] text-[#8f877b] uppercase md:flex">
              <span className="border border-[#c5a16e]/25 px-2 py-0.5 text-[#c5a16e]">
                PC
              </span>
              <span className="border border-[#c5a16e]/25 px-2 py-0.5 text-[#c5a16e]">
                Android
              </span>
            </div>

            <button
              type="button"
              onClick={() => onNavigate("prologue")}
              className="group flex cursor-pointer items-center gap-2 text-[10px] tracking-[0.3em] text-[#c5a16e]/85 uppercase hover:text-[#fff4e0]"
            >
              <span>Scroll</span>
              <ChevronDown className="animate-plumb h-4 w-4" />
            </button>
          </div>
        </div>
      </div>
    </section>
  );
}
