import { useState } from "react";
import { Radio, RadioGroup } from "@headlessui/react";
import { ChevronLeft, ChevronRight } from "lucide-react";
import { CHARACTERS } from "../data/charactersData";

export function CharactersSection() {
  const [selectedId, setSelectedId] = useState<string>(CHARACTERS[0].id);

  const activeIdx = Math.max(
    0,
    CHARACTERS.findIndex((c) => c.id === selectedId)
  );
  const current = CHARACTERS[activeIdx] ?? CHARACTERS[0];

  const step = (delta: number) => {
    const nextIdx = (activeIdx + delta + CHARACTERS.length) % CHARACTERS.length;
    setSelectedId(CHARACTERS[nextIdx].id);
  };

  return (
    <section
      id="characters"
      className="snap-section relative flex flex-col justify-center overflow-hidden border-t border-[#c5a16e]/15 bg-[#060608] py-16 sm:py-20"
    >
      {/* Dynamic Accent Ambient Light */}
      <div
        className="pointer-events-none absolute top-1/3 left-1/2 z-0 h-[560px] w-[560px] -translate-x-1/2 rounded-full blur-[180px] transition-colors duration-1000"
        style={{ backgroundColor: current.accentHex, opacity: 0.16 }}
      />

      {/* Subtle Giant Background Latin Watermark */}
      <div
        aria-hidden="true"
        className="font-display pointer-events-none absolute top-28 right-0 left-0 z-0 overflow-hidden text-center text-[110px] font-bold tracking-[0.22em] whitespace-nowrap text-[#ede6d8]/[0.025] select-none sm:text-[180px]"
      >
        {current.englishName}
      </div>

      <div className="relative z-10 mx-auto w-full max-w-[1480px] px-6 lg:px-14">
        {/* Header */}
        <div className="flex flex-col gap-4 md:flex-row md:items-end md:justify-between">
          <div>
            <div className="flex items-center gap-3">
              <span
                className="h-[1px] w-8 transition-colors duration-500"
                style={{ backgroundColor: current.accentHex }}
              />
              <span className="font-display text-[11px] tracking-[0.34em] text-[#c5a16e] uppercase">
                Chapter IV · Figures of Ash
              </span>
            </div>
            <h2 className="font-serif-kr mt-3 text-3xl font-medium tracking-[0.08em] text-[#f4ede0] sm:text-5xl">
              침묵 속의 이름들
            </h2>
          </div>

          <p className="max-w-md text-sm leading-[1.85] font-light text-[#afa798]">
            꺼진 불을 지키는 자, 소리를 막아 선 자, 새벽을 붙든 자 — 순례길 끝에서 마주하게 될 존재들.
          </p>
        </div>

        {/* Main Showcase Layout */}
        <div className="mt-12 grid gap-10 lg:grid-cols-12 lg:items-center">
          {/* Left: Headless UI Accessible Portrait RadioGroup Rail */}
          <RadioGroup
            value={current.id}
            onChange={setSelectedId}
            aria-label="등장인물 선택"
            className="order-3 flex gap-2.5 overflow-x-auto pb-2 lg:order-1 lg:col-span-2 lg:flex-col lg:overflow-visible lg:pb-0"
          >
            {CHARACTERS.map((char) => (
              <Radio
                key={char.id}
                value={char.id}
                className="group flex min-w-[142px] cursor-pointer items-center gap-3 border border-[#ede6d8]/8 bg-[#0b0b0f]/60 p-2 text-left opacity-60 transition-all duration-300 hover:border-[#c5a16e]/35 hover:opacity-100 data-[checked]:bg-[#15141a]/92 data-[checked]:opacity-100 lg:min-w-0"
                style={{
                  borderColor: char.id === current.id ? char.accentHex : undefined,
                }}
              >
                {({ checked }) => (
                  <>
                    <div className="h-14 w-11 shrink-0 overflow-hidden bg-[#050507]">
                      <img
                        src={char.portrait}
                        alt={char.name}
                        className="h-full w-full object-cover object-top transition-transform duration-500 group-hover:scale-105"
                      />
                    </div>
                    <div className="min-w-0 flex-1">
                      <div
                        className="truncate text-[10px] tracking-[0.1em]"
                        style={{ color: checked ? char.accentHex : "#8f877b" }}
                      >
                        {char.realm}
                      </div>
                      <div className="font-serif-kr truncate text-sm text-[#f2ebde]">
                        {char.name}
                      </div>
                    </div>
                  </>
                )}
              </Radio>
            ))}
          </RadioGroup>

          {/* Center: Full-Height Monumental Portrait */}
          <div className="order-1 flex flex-col items-center lg:order-2 lg:col-span-5">
            <div className="relative aspect-[3/4] w-full max-w-[460px]">
              <div
                className="pointer-events-none absolute inset-8 rounded-full blur-[70px] transition-colors duration-700"
                style={{ backgroundColor: current.accentHex, opacity: 0.24 }}
              />
              <img
                key={current.id}
                src={current.portrait}
                alt={`${current.epithet} ${current.name}`}
                className="portrait-mask animate-fade-up relative z-10 h-full w-full object-cover object-top drop-shadow-[0_24px_48px_rgba(0,0,0,0.9)]"
              />

              <div className="absolute right-0 bottom-6 left-0 z-20 flex items-center justify-between px-2">
                <button
                  type="button"
                  onClick={() => step(-1)}
                  aria-label="이전 인물"
                  className="flex h-10 w-10 cursor-pointer items-center justify-center border border-[#c5a16e]/35 bg-[#070709]/80 text-[#ede6d8] backdrop-blur-sm transition hover:border-[#e07b39] hover:text-white"
                >
                  <ChevronLeft className="h-4 w-4" />
                </button>
                <span className="font-display text-xs tracking-[0.26em] text-[#c5a16e]">
                  {String(activeIdx + 1).padStart(2, "0")} /{" "}
                  {String(CHARACTERS.length).padStart(2, "0")}
                </span>
                <button
                  type="button"
                  onClick={() => step(1)}
                  aria-label="다음 인물"
                  className="flex h-10 w-10 cursor-pointer items-center justify-center border border-[#c5a16e]/35 bg-[#070709]/80 text-[#ede6d8] backdrop-blur-sm transition hover:border-[#e07b39] hover:text-white"
                >
                  <ChevronRight className="h-4 w-4" />
                </button>
              </div>
            </div>
          </div>

          {/* Right: Restrained Mythic Profile */}
          <div
            key={`info-${current.id}`}
            className="animate-fade-up order-2 lg:order-3 lg:col-span-5"
          >
            <div className="inline-flex items-center gap-2 border border-[#ede6d8]/14 px-3 py-1 text-[10px] tracking-[0.2em] text-[#c7bfb0]">
              <span
                className="h-1.5 w-1.5 rotate-45"
                style={{ backgroundColor: current.accentHex }}
              />
              <span>{current.realm}</span>
            </div>

            <div className="mt-6">
              <p className="font-serif-kr text-sm tracking-[0.2em] text-[#b4a895]">
                {current.epithet}
              </p>
              <h3 className="font-serif-kr mt-1.5 text-4xl font-medium tracking-[0.1em] text-[#fff6e9] sm:text-5xl">
                {current.name}
              </h3>
              <p className="font-display mt-2.5 text-xs tracking-[0.32em] text-[#c5a16e]/80 uppercase">
                {current.englishName}
              </p>
            </div>

            <blockquote
              className="mt-8 border-l-2 pl-5"
              style={{ borderColor: current.accentHex }}
            >
              <p className="font-serif-kr text-base leading-[1.9] text-[#f3eadb]">
                {current.quote}
              </p>
            </blockquote>

            <p className="mt-6 text-sm leading-[2.05] font-light text-[#b5ac9d]">
              {current.lore}
            </p>

            <div className="mt-8 border-t border-[#c5a16e]/16 pt-6">
              <p className="font-serif-kr text-xs leading-[1.85] tracking-[0.06em] text-[#9b9387]">
                {current.whisper}
              </p>
            </div>
          </div>
        </div>
      </div>
    </section>
  );
}
