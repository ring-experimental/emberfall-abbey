export interface MediaItem {
  id: string;
  category: "cinema" | "art";
  badge: string;
  title: string;
  subtitle: string;
  duration?: string;
  type: "video" | "image";
  src: string;
  poster: string;
  description: string;
}

export const MEDIA_ITEMS: MediaItem[] = [
  {
    id: "trailer-real",
    category: "cinema",
    badge: "OFFICIAL TRAILER",
    title: "《잿불 수도원》 공식 시네마틱 트레일러",
    subtitle: "꺼진 불의 노래가 다시 시작된다",
    duration: "00:23",
    type: "video",
    src: "./videos/trailer-realistic.mp4",
    poster: "./art/poster-trailer.jpg",
    description:
      "폭풍우 몰아치는 해안 절벽의 수도원에서 얼어붙은 수평선 너머의 걷는 대성당까지, 다섯 세계의 편린을 하나로 담은 공식 통합 트레일러.",
  },
  {
    id: "art-hero",
    category: "art",
    badge: "KEY VISUAL",
    title: "잿불 수도원 공식 키 비주얼",
    subtitle: "폭풍우 절벽과 순례자",
    type: "image",
    src: "./art/hero-abbey-clean.jpg",
    poster: "./art/hero-abbey-clean.jpg",
    description: "무너진 고딕 대성당의 불빛을 바라보며 순례길에 선 재의 순례자.",
  },
  {
    id: "art-crest",
    category: "art",
    badge: "EMBLEM",
    title: "잿불 수도원 문장",
    subtitle: "균열 난 종과 일식의 고리",
    type: "image",
    src: "./art/crest-emberfall.jpg",
    poster: "./art/crest-emberfall.jpg",
    description:
      "금 간 청동 종 속에서 타오르는 작은 불씨와 장미창, 그리고 정점의 일식 고리를 새긴 수도원의 문장.",
  },
  {
    id: "art-belfry",
    category: "art",
    badge: "SCENE · II",
    title: "가라앉은 종루 — 침묵의 청동 종",
    subtitle: "도면에 없는 지하의 탑",
    type: "image",
    src: "./art/poster-02-belfry.jpg",
    poster: "./art/poster-02-belfry.jpg",
    description: "차가운 푸른 빛줄기가 내려오는 지하 석조 회랑과 쇠사슬에 매달린 청동 종.",
  },
  {
    id: "art-cruise",
    category: "art",
    badge: "SCENE · IV",
    title: "해무리호 — 멈춘 새벽의 갑판",
    subtitle: "안개 속에서 돌아온 배",
    type: "image",
    src: "./art/poster-04-cruise.jpg",
    poster: "./art/poster-04-cruise.jpg",
    description: "폭풍우 밤바다 위 황동 해무리 고리 아래로 내리꽂히는 푸른 번개.",
  },
  {
    id: "art-walk",
    category: "art",
    badge: "SCENE · V",
    title: "걷는 수도원 — 수평선의 행진",
    subtitle: "얼어붙은 수평선 너머",
    type: "image",
    src: "./art/poster-05-walk.jpg",
    poster: "./art/poster-05-walk.jpg",
    description: "일식의 하늘 아래 고딕 대성당을 등에 얹고 걸어가는 거대한 그림자들.",
  },
  {
    id: "art-askara",
    category: "art",
    badge: "PORTRAIT",
    title: "요람의 어미, 아스카라",
    subtitle: "빈 요람을 지키는 고대의 용",
    type: "image",
    src: "./art/boss-askara.jpg",
    poster: "./art/boss-askara.jpg",
    description: "검은 현무암 비늘 사이로 붉은 열기를 품은 채 빈 요람을 끌어안은 아스카라.",
  },
  {
    id: "art-moth",
    category: "art",
    badge: "PORTRAIT",
    title: "빛을 먹는 것",
    subtitle: "스테인드글라스의 그림자",
    type: "image",
    src: "./art/boss-moth.jpg",
    poster: "./art/boss-moth.jpg",
    description: "어둠 속에서 불빛을 탐하며 은빛 가루를 흩날리는 거대한 나방.",
  },
  {
    id: "art-captain",
    category: "art",
    badge: "PORTRAIT",
    title: "선장 이안 해로",
    subtitle: "황동 해무리 고리 아래에서",
    type: "image",
    src: "./art/boss-captain.jpg",
    poster: "./art/boss-captain.jpg",
    description: "폭풍우 쏟아지는 밤, 멈춰 선 새벽을 지키는 해무리호의 선장.",
  },
];
