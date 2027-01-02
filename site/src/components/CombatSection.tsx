import { useState } from "react";
import { Swords } from "lucide-react";
import { PILGRIM_VOWS, RELIC_SHOWCASE } from "../data/loreData";

export function CombatSection() {
  const [failedIcons, setFailedIcons] = useState<Record<string, boolean>>({});

  return (
    <section
      id="combat"
      className="snap-section relative flex flex-col justify-center overflow-hidden border-t border-[#c5a16e]/15 bg-[#070709] py-16 sm:py-20"
    >
      <div className="pointer-events-none absolute right-0 bottom-0 h-[440px] w-[540px] rounded-full bg-[#e07b39]/8 blur-[160px]" />

      <div className="relative z-10 mx-auto w-full max-w-[1440px] px-6 lg:px-14">
        {/* Header */}
        <div className="flex flex-col gap-4 md:flex-row md:items-end md:justify-between">
          <div>
            <div className="flex items-center gap-3">
              <span className="h-[1px] w-8 bg-[#e07b39]" />
              <span className="font-display text-[11px] tracking-[0.34em] text-[#c5a16e] uppercase">
                Chapter V · The Pilgrim&apos;s Vow
              </span>
            </div>
            <h2 className="font-serif-kr mt-3 text-3xl font-medium tracking-[0.08em] text-[#f4ede0] sm:text-5xl">
              순례의 길
            </h2>
          </div>
          <p className="max-w-md text-sm leading-[1.85] font-light text-[#afa798]">
            서두르지 마세요. 죽은 자들은 시간이 많으니까요.
          </p>
        </div>

        {/* 3 Poetic Combat & Exploration Pillars */}
        <div className="mt-12 grid gap-6 md:grid-cols-3 lg:gap-8">
          {PILGRIM_VOWS.map((vow) => (
            <article
              key={vow.roman}
              className="gothic-frame flex flex-col justify-between p-8 transition-all duration-500 hover:border-[#e07b39]/45"
            >
              <div>
                <div className="flex items-center justify-between">
                  <span className="font-display text-xs tracking-[0.26em] text-[#e07b39]">
                    {vow.roman}
                  </span>
                  <span className="font-display text-[10px] tracking-[0.24em] text-[#7c756b] uppercase">
                    {vow.latin}
                  </span>
                </div>
                <h3 className="font-serif-kr mt-5 text-2xl font-medium tracking-[0.06em] text-[#fff5e4]">
                  {vow.title}
                </h3>
                <p className="mt-4 text-sm leading-[1.95] font-light text-[#b5ac9d]">
                  {vow.description}
                </p>
              </div>
              <p className="font-serif-kr mt-7 border-t border-[#c5a16e]/16 pt-4 text-xs leading-[1.8] text-[#cbbca6]">
                {vow.quote}
              </p>
            </article>
          ))}
        </div>

        {/* Relics & Artifacts of Ash */}
        <div className="mt-16">
          <div className="divider-ornament mb-8">
            <span className="font-display text-[11px] tracking-[0.34em] text-[#c5a16e] uppercase">
              Relics of Ash · 남겨진 성물과 유품
            </span>
          </div>
          <div className="grid gap-4 sm:grid-cols-2 lg:grid-cols-4">
            {RELIC_SHOWCASE.map((item) => (
              <div
                key={item.id}
                className="flex items-start gap-4 border border-[#ede6d8]/10 bg-[#0b0b0f]/80 p-4 transition duration-300 hover:border-[#c5a16e]/40"
              >
                <div className="flex h-12 w-12 shrink-0 items-center justify-center border border-[#c5a16e]/20 bg-[#141216]">
                  {!failedIcons[item.id] ? (
                    <img
                      src={`./icons/${item.id}.png`}
                      alt={item.name}
                      onError={() =>
                        setFailedIcons((prev) => ({ ...prev, [item.id]: true }))
                      }
                      className="h-9 w-9 object-contain"
                    />
                  ) : (
                    <Swords className="h-5 w-5 text-[#c5a16e]/75" />
                  )}
                </div>
                <div className="min-w-0 flex-1">
                  <div className="text-[10px] tracking-[0.14em] text-[#c5a16e]">
                    {item.kind}
                  </div>
                  <div className="font-serif-kr mt-0.5 text-sm font-medium text-[#f2ebde]">
                    {item.name}
                  </div>
                  <p className="mt-1.5 text-[11px] leading-[1.7] font-light text-[#9c9487]">
                    {item.desc}
                  </p>
                </div>
              </div>
            ))}
          </div>
        </div>
      </div>
    </section>
  );
}
