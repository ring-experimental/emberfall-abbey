interface SideIndicatorProps {
  activeSection: string;
  accentHex: string;
  onNavigate: (id: string) => void;
}

const ITEMS = [
  { id: "hero", roman: "I", label: "서막" },
  { id: "prologue", roman: "II", label: "서사" },
  { id: "world", roman: "III", label: "세계" },
  { id: "characters", roman: "IV", label: "인물" },
  { id: "combat", roman: "V", label: "순례의 길" },
  { id: "media", roman: "VI", label: "아카이브" },
];

export function SideIndicator({
  activeSection,
  accentHex,
  onNavigate,
}: SideIndicatorProps) {
  return (
    <aside
      aria-label="페이지 챕터 인디케이터"
      className="fixed top-1/2 right-5 z-40 hidden -translate-y-1/2 flex-col items-end gap-4 xl:flex"
    >
      <div className="relative flex flex-col items-center gap-5 py-3">
        {/* Hairline cathedral plumb line */}
        <div className="pointer-events-none absolute top-0 bottom-0 right-[6px] w-[1px] bg-gradient-to-b from-transparent via-[#c5a16e]/30 to-transparent" />

        {ITEMS.map((item) => {
          const isActive = activeSection === item.id;
          return (
            <button
              key={item.id}
              type="button"
              onClick={() => onNavigate(item.id)}
              className="group relative flex cursor-pointer items-center justify-end gap-3"
              aria-label={`${item.roman} ${item.label} 섹션으로 이동`}
            >
              <span
                className="font-serif-kr pointer-events-none absolute right-6 translate-x-2 whitespace-nowrap border border-[#c5a16e]/35 bg-[#070709]/92 px-2.5 py-1 text-[11px] tracking-[0.14em] text-[#f5ebd6] opacity-0 shadow-lg backdrop-blur-md transition-all duration-200 group-hover:translate-x-0 group-hover:opacity-100"
              >
                <span className="font-display mr-1.5 text-[10px] text-[#c5a16e]/85">
                  {item.roman}
                </span>
                {item.label}
              </span>

              <span
                className={`relative z-10 flex h-3.5 w-3.5 items-center justify-center transition-all duration-300 ${
                  isActive ? "scale-110" : "scale-90 opacity-60 group-hover:opacity-100"
                }`}
              >
                <span
                  className="block h-2 w-2 rotate-45 border transition-all duration-300"
                  style={{
                    borderColor: isActive ? accentHex : "rgba(197, 161, 110, 0.55)",
                    backgroundColor: isActive ? accentHex : "rgba(7, 7, 9, 0.9)",
                    boxShadow: isActive ? `0 0 12px ${accentHex}` : "none",
                  }}
                />
              </span>
            </button>
          );
        })}
      </div>
    </aside>
  );
}
