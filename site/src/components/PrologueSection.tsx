export function PrologueSection() {
  const verses = [
    {
      roman: "I",
      title: "꺼진 등불",
      text: "바다가 돌려보낸 재의 순례자. 성문 위의 불빛을 따라 절벽을 오르면, 한때 성인의 불씨를 지키던 무너진 수도원이 모습을 드러낸다.",
      accent: "#e07b39",
    },
    {
      roman: "II",
      title: "네 번째 종소리",
      text: "종은 하루에 세 번만 울리기로 되어 있었다. 그러나 침묵이 내려앉은 밤, 돌바닥 너머 깊은 어둠 속에서 아무도 치지 않은 종소리가 들려온다.",
      accent: "#6ba7d4",
    },
    {
      roman: "III",
      title: "돌아온 바다와 발소리",
      text: "등대가 꺼진 밤 사라졌던 배가 안개 속에서 되돌아오고, 얼어붙은 수평선 너머에서는 거대한 무언가가 아직도 걸음을 멈추지 않았다.",
      accent: "#d9b45b",
    },
  ];

  return (
    <section
      id="prologue"
      className="snap-section relative flex flex-col justify-center overflow-hidden border-t border-[#c5a16e]/15 bg-[#070709] py-16 sm:py-20"
    >
      {/* Subtle Parallax Background Art */}
      <div className="pointer-events-none absolute inset-0 z-0">
        <img
          src="./art/hero-abbey-clean.jpg"
          alt=""
          className="h-full w-full object-cover object-center opacity-[0.12] blur-[2px]"
        />
        <div className="absolute inset-0 bg-gradient-to-b from-[#070709] via-[#070709]/82 to-[#070709]" />
      </div>

      <div className="relative z-10 mx-auto max-w-[1380px] px-6 lg:px-14">
        <div className="divider-ornament mx-auto max-w-md">
          <span className="font-display text-[11px] tracking-[0.36em] text-[#c5a16e] uppercase">
            Prologue · 서사
          </span>
        </div>

        {/* Poetic Opening Lament */}
        <div className="mx-auto mt-12 max-w-4xl text-center">
          <p className="font-serif-kr text-2xl leading-[1.75] font-light text-[#f3ecde] sm:text-4xl sm:leading-[1.6]">
            “…눈을 뜨셨군요, 재의 순례자여.
            <br />
            <span className="text-metallic font-normal">
              바다가 당신을 돌려보냈습니다.”
            </span>
          </p>
          <p className="font-serif-kr mt-6 text-xs tracking-[0.22em] text-[#b4a895]">
            — 순례자의 성소, 수녀 아델
          </p>
        </div>

        {/* 3 Mysterious Narrative Fragments */}
        <div className="mt-20 grid gap-6 md:grid-cols-3 lg:gap-8">
          {verses.map((v) => (
            <article
              key={v.roman}
              className="gothic-frame group flex flex-col justify-between p-8 transition-all duration-500 hover:border-[#c5a16e]/45"
            >
              <div>
                <div className="flex items-center justify-between">
                  <span
                    className="font-display text-xs tracking-[0.28em]"
                    style={{ color: v.accent }}
                  >
                    FRAGMENT {v.roman}
                  </span>
                  <span
                    className="h-1.5 w-1.5 rotate-45 transition-transform duration-500 group-hover:rotate-90"
                    style={{ backgroundColor: v.accent }}
                  />
                </div>
                <h3 className="font-serif-kr mt-5 text-xl font-medium tracking-[0.06em] text-[#f4ede0]">
                  {v.title}
                </h3>
                <p className="mt-4 text-sm leading-[1.95] font-light text-[#b5ac9d]">
                  {v.text}
                </p>
              </div>
            </article>
          ))}
        </div>

        {/* Quiet Closing Epigraph */}
        <p className="font-serif-kr mt-16 text-center text-sm tracking-[0.14em] text-[#8f877b]">
          재는 식어도, 노래는 남는다.
        </p>
      </div>
    </section>
  );
}
