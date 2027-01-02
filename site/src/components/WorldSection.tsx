import { Tab, TabGroup, TabList } from "@headlessui/react";
import { Play } from "lucide-react";
import { STAGES, type StageEntry } from "../data/worldData";

interface WorldSectionProps {
  activeStageId: StageEntry["id"];
  onChangeStage: (id: StageEntry["id"]) => void;
  onOpenTrailer: () => void;
}

export function WorldSection({
  activeStageId,
  onChangeStage,
  onOpenTrailer,
}: WorldSectionProps) {
  const stageIdx = Math.max(
    0,
    STAGES.findIndex((s) => s.id === activeStageId)
  );
  const stage = STAGES[stageIdx] ?? STAGES[0];

  return (
    <section
      id="world"
      className="snap-section relative flex flex-col justify-center overflow-hidden border-t border-[#c5a16e]/15 bg-[#070709] py-16 sm:py-20"
    >
      {/* Dynamic full-bleed ambient tint */}
      <div
        className={`pointer-events-none absolute inset-0 z-0 bg-gradient-to-br transition-all duration-1000 ${stage.ambientClass}`}
      />
      <div
        className="pointer-events-none absolute -top-40 left-1/4 z-0 h-[520px] w-[720px] rounded-full blur-[160px] transition-colors duration-1000"
        style={{ backgroundColor: stage.accentGlow, opacity: 0.42 }}
      />

      <div className="relative z-10 mx-auto w-full max-w-[1480px] px-6 lg:px-14">
        {/* Section Header */}
        <div className="flex flex-col gap-4 md:flex-row md:items-end md:justify-between">
          <div>
            <div className="flex items-center gap-3">
              <span
                className="h-[1px] w-8 transition-colors duration-500"
                style={{ backgroundColor: stage.accentHex }}
              />
              <span className="font-display text-[11px] tracking-[0.34em] text-[#c5a16e] uppercase">
                Chapter III · The Realms
              </span>
            </div>
            <h2 className="font-serif-kr mt-3 text-3xl font-medium tracking-[0.08em] text-[#f4ede0] sm:text-5xl">
              불씨가 머문 땅
            </h2>
          </div>

          <p className="max-w-md text-sm leading-[1.85] font-light text-[#afa798]">
            절벽의 수도원 너머로, 지도에도 적히지 않은 다섯 겹의 어둠이 이어진다.
          </p>
        </div>

        {/* Headless UI Accessible 5-Realm TabGroup */}
        <TabGroup
          selectedIndex={stageIdx}
          onChange={(idx) => {
            const next = STAGES[idx];
            if (next) onChangeStage(next.id);
          }}
        >
          <TabList
            aria-label="세계 지역 선택"
            className="mt-10 grid grid-cols-2 gap-2 sm:grid-cols-3 lg:grid-cols-5 lg:gap-3"
          >
            {STAGES.map((item) => (
              <Tab
                key={item.id}
                className="group relative cursor-pointer overflow-hidden border border-[#ede6d8]/10 bg-[#0b0b0f]/60 p-4 text-left transition-all duration-300 hover:border-[#c5a16e]/40 hover:bg-[#121116]/70 data-[selected]:bg-[#121116]/92 data-[selected]:shadow-[0_12px_36px_rgba(0,0,0,0.45)]"
                style={{
                  borderColor: item.id === stage.id ? item.accentHex : undefined,
                }}
              >
                {({ selected }) => (
                  <>
                    <div
                      className="pointer-events-none absolute inset-x-0 top-0 h-[2px] transition-opacity duration-300"
                      style={{
                        backgroundColor: item.accentHex,
                        opacity: selected ? 1 : 0,
                      }}
                    />
                    <div className="flex items-center justify-between">
                      <span
                        className="font-display text-xs tracking-[0.22em]"
                        style={{ color: selected ? item.accentHex : "#8f877b" }}
                      >
                        {item.roman}
                      </span>
                      {selected && (
                        <span
                          className="h-1.5 w-1.5 rounded-full"
                          style={{
                            backgroundColor: item.accentHex,
                            boxShadow: `0 0 10px ${item.accentHex}`,
                          }}
                        />
                      )}
                    </div>
                    <div
                      className={`font-serif-kr mt-2 text-base tracking-[0.06em] transition-colors ${
                        selected ? "font-medium text-[#fff6e9]" : "text-[#bfb7a9]"
                      }`}
                    >
                      {item.title}
                    </div>
                    <div className="mt-1 truncate text-[10px] tracking-[0.16em] text-[#7c756b]">
                      {item.subtitle}
                    </div>
                  </>
                )}
              </Tab>
            ))}
          </TabList>

          {/* Atmospheric Widescreen Visual + Poetic Whisper Panel */}
          <div className="mt-8 grid gap-8 lg:grid-cols-12 lg:items-center">
            <div className="lg:col-span-7">
              <div className="gothic-frame overflow-hidden">
                <div className="relative aspect-[16/9] w-full overflow-hidden bg-[#050507]">
                  <img
                    key={stage.id}
                    src={stage.poster}
                    alt={`${stage.title} — ${stage.subtitle}`}
                    className="animate-ken-burns h-full w-full object-cover"
                  />
                  <div className="pointer-events-none absolute inset-0 bg-gradient-to-t from-[#070709]/88 via-transparent to-[#070709]/35" />

                  {stage.statusNote && (
                    <div className="absolute top-4 left-4">
                      <span
                        className="border bg-[#070709]/75 px-3 py-1 text-[10px] tracking-[0.2em] backdrop-blur-md"
                        style={{
                          borderColor: `${stage.accentHex}70`,
                          color: stage.accentHex,
                        }}
                      >
                        {stage.statusNote}
                      </span>
                    </div>
                  )}

                  <div className="absolute right-5 bottom-5 left-5 flex flex-wrap items-end justify-between gap-3">
                    <div>
                      <div className="font-display text-[10px] tracking-[0.32em] text-[#d9c9ad]/85 uppercase">
                        {stage.englishTitle}
                      </div>
                      <div className="font-serif-kr mt-1 text-2xl font-medium tracking-[0.08em] text-[#fff6e9]">
                        {stage.title}
                      </div>
                    </div>

                    <button
                      type="button"
                      onClick={onOpenTrailer}
                      className="flex cursor-pointer items-center gap-2 border px-4 py-2 text-xs tracking-[0.14em] text-[#fff6e9] backdrop-blur-md transition-all hover:scale-[1.02]"
                      style={{
                        borderColor: stage.accentHex,
                        backgroundColor: `${stage.accentHex}30`,
                      }}
                    >
                      <Play className="h-3.5 w-3.5 fill-current" />
                      <span>공식 트레일러 감상</span>
                    </button>
                  </div>
                </div>
              </div>
            </div>

            {/* Right: Restrained Lore & Weathered Inscriptions */}
            <div key={stage.id} className="animate-fade-up lg:col-span-5">
              <div className="gothic-frame p-7 sm:p-9">
                <div
                  className="font-display text-[11px] tracking-[0.28em] uppercase"
                  style={{ color: stage.accentHex }}
                >
                  {stage.roman} · {stage.subtitle}
                </div>

                <h3 className="font-serif-kr mt-3 text-2xl leading-[1.45] font-medium tracking-[0.04em] text-[#fff6e9] sm:text-[28px]">
                  {stage.tagline}
                </h3>

                <p className="mt-5 text-sm leading-[2.0] font-light text-[#bdb4a5]">
                  {stage.description}
                </p>

                <blockquote
                  className="mt-7 border-l-2 pl-4"
                  style={{ borderColor: stage.accentHex }}
                >
                  <p className="font-serif-kr text-sm leading-[1.85] text-[#f0e6d4]">
                    {stage.quote}
                  </p>
                  <footer className="mt-2 text-[11px] tracking-[0.14em] text-[#8f877b]">
                    — {stage.quoteSource}
                  </footer>
                </blockquote>

                <div className="mt-8 border-t border-[#c5a16e]/16 pt-6">
                  <div className="font-display text-[10px] tracking-[0.28em] text-[#c5a16e]/80 uppercase">
                    벽에 새겨진 단편
                  </div>
                  <ul className="mt-3.5 space-y-2.5">
                    {stage.fragments.map((line) => (
                      <li
                        key={line}
                        className="font-serif-kr flex items-start gap-2.5 text-xs leading-[1.85] text-[#c9c0b1]"
                      >
                        <span
                          className="mt-2 h-1 w-1 shrink-0 rotate-45"
                          style={{ backgroundColor: stage.accentHex }}
                        />
                        <span>“{line}”</span>
                      </li>
                    ))}
                  </ul>
                </div>
              </div>
            </div>
          </div>
        </TabGroup>
      </div>
    </section>
  );
}
