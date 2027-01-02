import { useState } from "react";
import { Tab, TabGroup, TabList } from "@headlessui/react";
import { Film, Image as ImageIcon, Play } from "lucide-react";
import { MEDIA_ITEMS, type MediaItem } from "../data/mediaData";

interface MediaSectionProps {
  onOpenMedia: (item: MediaItem) => void;
}

type FilterKey = "all" | "cinema" | "art";

const MEDIA_TABS: [FilterKey, string][] = [
  ["all", "전체"],
  ["cinema", "공식 영상"],
  ["art", "아트워크"],
];

export function MediaSection({ onOpenMedia }: MediaSectionProps) {
  const [tabIdx, setTabIdx] = useState(0);
  const filter = MEDIA_TABS[tabIdx]?.[0] ?? "all";

  const featured = MEDIA_ITEMS[0];
  const filtered =
    filter === "all"
      ? MEDIA_ITEMS.slice(1)
      : MEDIA_ITEMS.filter((item) => item.category === filter);

  return (
    <section
      id="media"
      className="snap-section relative overflow-hidden border-t border-[#c5a16e]/15 bg-[#060608] py-24 sm:py-32"
    >
      <div className="relative z-10 mx-auto max-w-[1480px] px-6 lg:px-14">
        {/* Header + Headless UI Media Filter TabGroup */}
        <div className="flex flex-col gap-6 md:flex-row md:items-end md:justify-between">
          <div>
            <div className="flex items-center gap-3">
              <span className="h-[1px] w-8 bg-[#c5a16e]" />
              <span className="font-display text-[11px] tracking-[0.34em] text-[#c5a16e] uppercase">
                Chapter VI · Archive
              </span>
            </div>
            <h2 className="font-serif-kr mt-3 text-3xl font-medium tracking-[0.08em] text-[#f4ede0] sm:text-5xl">
              영상 · 아트워크
            </h2>
          </div>

          <TabGroup selectedIndex={tabIdx} onChange={setTabIdx}>
            <TabList aria-label="아카이브 카테고리" className="flex flex-wrap gap-2">
              {MEDIA_TABS.map(([key, label]) => (
                <Tab
                  key={key}
                  className="cursor-pointer border border-[#ede6d8]/12 bg-[#0c0c10] px-4 py-2 text-xs tracking-[0.12em] text-[#9b9387] transition hover:border-[#c5a16e]/40 hover:text-[#ede6d8] data-[selected]:border-[#e07b39] data-[selected]:bg-[#e07b39]/18 data-[selected]:text-[#fff5e4]"
                >
                  {label}
                </Tab>
              ))}
            </TabList>
          </TabGroup>
        </div>

        {/* Featured Official Trailer Banner */}
        {filter === "all" && (
          <button
            type="button"
            onClick={() => onOpenMedia(featured)}
            className="gothic-frame group mt-10 grid w-full cursor-pointer overflow-hidden text-left transition-all duration-500 hover:border-[#e07b39]/65 lg:grid-cols-12"
          >
            <div className="relative aspect-[16/9] overflow-hidden bg-[#040406] lg:col-span-8 lg:aspect-auto lg:min-h-[380px]">
              <img
                src={featured.poster}
                alt={featured.title}
                className="h-full w-full object-cover transition-transform duration-700 group-hover:scale-105"
              />
              <div className="absolute inset-0 bg-gradient-to-t from-[#070709]/80 via-[#070709]/20 to-transparent" />
              <div className="absolute inset-0 flex items-center justify-center">
                <span className="flex h-20 w-20 items-center justify-center rounded-full border border-[#e07b39]/80 bg-[#070709]/65 text-[#fff4e0] backdrop-blur-md transition-all duration-300 group-hover:scale-110 group-hover:border-[#ffd296] group-hover:bg-[#e07b39]/40 group-hover:shadow-[0_0_40px_rgba(224,123,57,0.55)]">
                  <Play className="ml-1 h-7 w-7 fill-current" />
                </span>
              </div>
              <div className="absolute bottom-4 left-4 flex items-center gap-2 text-[11px] tracking-[0.18em]">
                <span className="border border-[#e07b39]/70 bg-[#070709]/80 px-2.5 py-1 text-[#ffcaa0]">
                  {featured.badge}
                </span>
                {featured.duration && (
                  <span className="font-display border border-[#ede6d8]/20 bg-[#070709]/75 px-2.5 py-1 text-[#e6decb]">
                    {featured.duration}
                  </span>
                )}
              </div>
            </div>

            <div className="flex flex-col justify-between p-7 sm:p-9 lg:col-span-4">
              <div>
                <div className="font-serif-kr text-xs tracking-[0.16em] text-[#c5a16e]">
                  {featured.subtitle}
                </div>
                <h3 className="font-serif-kr mt-3 text-2xl leading-[1.45] font-medium text-[#fff6e9]">
                  {featured.title}
                </h3>
                <p className="mt-4 text-sm leading-[1.9] font-light text-[#b5ac9d]">
                  {featured.description}
                </p>
              </div>
              <div className="mt-8 flex items-center gap-2 border-t border-[#c5a16e]/20 pt-5 text-xs tracking-[0.16em] text-[#e07b39]">
                <Play className="h-3.5 w-3.5 fill-current" />
                <span>트레일러 감상하기</span>
              </div>
            </div>
          </button>
        )}

        {/* Gallery Grid */}
        <div className="mt-8 grid gap-5 sm:grid-cols-2 lg:grid-cols-3">
          {filtered.map((item) => (
            <button
              key={item.id}
              type="button"
              onClick={() => onOpenMedia(item)}
              className="group relative flex cursor-pointer flex-col overflow-hidden border border-[#ede6d8]/10 bg-[#0c0c10] text-left transition-all duration-300 hover:-translate-y-0.5 hover:border-[#c5a16e]/55"
            >
              <div className="relative aspect-[16/10] w-full overflow-hidden bg-[#050507]">
                <img
                  src={item.poster}
                  alt={item.title}
                  className={`h-full w-full transition-transform duration-700 group-hover:scale-105 ${
                    item.type === "image" && item.id !== "art-hero"
                      ? "bg-[#060608] object-contain p-2"
                      : "object-cover"
                  }`}
                />
                <div className="absolute inset-0 bg-gradient-to-t from-[#070709]/85 via-transparent to-transparent" />

                <div className="absolute inset-0 flex items-center justify-center opacity-80 transition-opacity group-hover:opacity-100">
                  <span className="flex h-12 w-12 items-center justify-center rounded-full border border-[#c5a16e]/65 bg-[#070709]/65 text-[#fff4e0] backdrop-blur-sm transition-transform duration-300 group-hover:scale-110 group-hover:border-[#e07b39]">
                    {item.type === "video" ? (
                      <Play className="ml-0.5 h-4 w-4 fill-current" />
                    ) : (
                      <ImageIcon className="h-4 w-4" />
                    )}
                  </span>
                </div>

                <span className="absolute top-3 left-3 flex items-center gap-1.5 border border-[#c5a16e]/35 bg-[#070709]/80 px-2 py-0.5 text-[10px] tracking-[0.14em] text-[#d9c7a6] backdrop-blur-sm">
                  {item.type === "video" ? (
                    <Film className="h-3 w-3 text-[#e07b39]" />
                  ) : (
                    <ImageIcon className="h-3 w-3 text-[#c5a16e]" />
                  )}
                  <span>{item.badge}</span>
                </span>

                {item.duration && (
                  <span className="font-display absolute right-3 bottom-3 bg-[#070709]/85 px-2 py-0.5 text-[10px] tracking-[0.16em] text-[#f2ebde]">
                    {item.duration}
                  </span>
                )}
              </div>

              <div className="flex flex-1 flex-col justify-between p-4">
                <div>
                  <h4 className="font-serif-kr text-[15px] font-medium text-[#f2ebde] transition-colors group-hover:text-[#ffdfc0]">
                    {item.title}
                  </h4>
                  <p className="mt-1.5 text-xs font-light text-[#8f877b]">
                    {item.subtitle}
                  </p>
                </div>
              </div>
            </button>
          ))}
        </div>
      </div>
    </section>
  );
}
