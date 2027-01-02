export interface StageEntry {
  id: "abbey" | "belfry" | "cradle" | "cruise" | "walk";
  roman: string;
  title: string;
  englishTitle: string;
  subtitle: string;
  tagline: string;
  description: string;
  quote: string;
  quoteSource: string;
  accentHex: string;
  accentGlow: string;
  ambientClass: string;
  poster: string;
  fragments: string[];
  statusNote?: string;
}

export const STAGES: StageEntry[] = [
  {
    id: "abbey",
    roman: "I",
    title: "잿불 수도원",
    englishTitle: "EMBERFALL ABBEY",
    subtitle: "바다 절벽의 성역",
    tagline: "불이 꺼지던 밤, 석상이 일어나 걸었다.",
    description:
      "거친 파도가 들이치는 검은 해안 절벽 위, 한때 성인의 불씨를 지키던 고딕 수도원. 등불이 사그라든 뒤 회랑에는 침묵만 남았고, 바다가 돌려보낸 순례자는 무너진 성문 너머 희미한 불빛을 따라 첫 발을 내딛는다.",
    quote: "“성문 위의 불을 보고 오셨지요. 누군가 돌아올까 봐, 꺼뜨리지 않고 있었습니다.”",
    quoteSource: "순례자의 성소, 수녀 아델",
    accentHex: "#e07b39",
    accentGlow: "rgba(224, 123, 57, 0.3)",
    ambientClass: "from-[#e07b39]/22 via-[#180e08]/45 to-[#070709]",
    poster: "./art/poster-01-abbey.jpg",
    fragments: [
      "난파선 해안에서 절벽을 오르면 꺼져 가는 성소의 불이 보인다.",
      "형제여, 종이 울리거든 돌아오지 마시오. 석상이 걷기 시작했소.",
    ],
  },
  {
    id: "belfry",
    roman: "II",
    title: "가라앉은 종루",
    englishTitle: "THE SUNKEN BELFRY",
    subtitle: "도면에 없는 지하의 탑",
    tagline: "세 번의 종소리 뒤에, 아무도 치지 않은 네 번째 울림.",
    description:
      "수도원의 옛 도면 어디에도 적혀 있지 않은, 땅 아래로 거꾸로 가라앉은 종탑. 차가운 푸른 불빛만이 깊은 석조 회랑을 비추며, 물이 고인 어둠 속에서는 시체도 벽도 쉬이 믿어서는 안 된다.",
    quote: "“저는 종을 세 번만 울렸습니다. 그런데… 네 번째 종소리를, 당신도 들으셨지요?”",
    quoteSource: "성소의 기록",
    accentHex: "#6ba7d4",
    accentGlow: "rgba(107, 167, 212, 0.3)",
    ambientClass: "from-[#4b84b4]/22 via-[#0a121b]/50 to-[#070709]",
    poster: "./art/poster-02-belfry.jpg",
    fragments: [
      "푸른 불은 죽은 자들의 것. 이유 없이 따뜻한 촛불은 산 사람이 켰다.",
      "물은 발소리를 듣는다. 돌에서 돌로 건너라.",
    ],
  },
  {
    id: "cradle",
    roman: "III",
    title: "불의 요람",
    englishTitle: "CRADLE OF FIRE",
    subtitle: "잠에서 깬 깊은 산",
    tagline: "종소리가 멎자, 발밑의 땅이 숨을 쉬기 시작했다.",
    description:
      "종루의 바닥 너머로 더운 바람이 스며드는 화산의 심연. 오래전 수도원이 산에서 가져온 첫 불씨의 기원이 이곳에 잠들어 있으며, 흰 연기와 붉은 열기가 번갈아 솟는 어둠 아래 거대한 그림자가 천천히 몸을 뒤척인다.",
    quote: "“성 아우렐께서 불씨를 어디서 얻으셨는지, 저희는… 묻지 않기로 배웠지요.”",
    quoteSource: "오래된 성가 여백의 글",
    accentHex: "#f05a28",
    accentGlow: "rgba(240, 90, 40, 0.32)",
    ambientClass: "from-[#d44419]/24 via-[#1c0905]/50 to-[#070709]",
    poster: "./art/poster-03-cradle.jpg",
    fragments: [
      "흰 숨은 들어 올리고, 붉은 숨은 태운다. 산은 번갈아 쉰다.",
      "벽이 숨을 쉬면 그 너머는 비어 있다.",
    ],
  },
  {
    id: "cruise",
    roman: "IV",
    title: "해무리호",
    englishTitle: "SS HAEMURI",
    subtitle: "안개 속에서 돌아온 배",
    tagline: "새벽이 오지 않는다면, 도착할 곳도 없다.",
    description:
      "등대 대신 타오르던 수도원의 불이 꺼지던 밤, 폭풍우 너머로 사라졌던 거대 여객선. 모든 등불을 끈 채 짙은 해무 속에 정박한 배의 젖은 갑판 위로는 이름 모를 푸른 불꽃이 흐르고, 끝나지 않은 연주 소리가 안개를 가른다.",
    quote: "“해무리호에 오신 것을 환영합니다. 저녁 만찬은 일곱 시, 입항은 새벽입니다.”",
    quoteSource: "젖은 승선 안내판",
    accentHex: "#38b6ff",
    accentGlow: "rgba(56, 182, 255, 0.3)",
    ambientClass: "from-[#1c75bc]/24 via-[#06101a]/55 to-[#070709]",
    poster: "./art/poster-04-cruise.jpg",
    fragments: [
      "젖은 바닥은 전기를 나른다. 끊어진 전선이 울면 물에서 나와라.",
      "앙코르가 끝날 때까지 자리를 뜨지 마십시오.",
    ],
  },
  {
    id: "walk",
    roman: "V",
    title: "걷는 수도원",
    englishTitle: "THE WALKING ABBEY",
    subtitle: "얼어붙은 수평선 너머",
    tagline: "땅에 선 수도원은 하나뿐이었다.",
    description:
      "바다가 얼어붙은 날, 해안에 건물만 한 발자국이 찍혔다. 안개 너머로 움직이는 거대한 그림자 위에는 수백 개의 촛불이 흔들리는 또 하나의 대성당이 서 있으며, 그 안의 신도들은 아직도 식어 가는 심장의 박동을 따라 걷고 있다.",
    quote: "“옛 성가에 이런 구절이 있어요. ‘우리는 멈춘 자들이라.’ 저는 늘 겸손의 말인 줄 알았습니다.”",
    quoteSource: "미답의 기록",
    accentHex: "#d9b45b",
    accentGlow: "rgba(217, 180, 91, 0.3)",
    ambientClass: "from-[#c99e44]/22 via-[#171209]/50 to-[#070709]",
    poster: "./art/poster-05-walk.jpg",
    statusNote: "기록 소실 · 심연의 끝",
    fragments: [
      "등이 먼저 흔들리고, 그다음에 바닥이 따라온다.",
      "고삐는 오래전에 끊어졌다.",
    ],
  },
];
