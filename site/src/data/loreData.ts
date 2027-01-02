export interface VowPillar {
  roman: string;
  title: string;
  latin: string;
  quote: string;
  description: string;
}

export const PILGRIM_VOWS: VowPillar[] = [
  {
    roman: "I",
    title: "숨을 읽는 검",
    latin: "READ THE BREATH",
    quote: "“강한 적은 때리기 전에 숨을 고릅니다.”",
    description:
      "모든 일격에는 찰나의 예고가 깃든다. 칼날이 번쩍이는 순간 방패를 들어 적의 자세를 무너뜨리거나, 어둠 속에 몸을 낮춰 등 뒤를 찔러라. 승패는 요행이 아니라 흔들리지 않는 관찰에서 갈린다.",
  },
  {
    roman: "II",
    title: "성소와 두 성배",
    latin: "SANCTUARY & CHALICE",
    quote: "“성소에서 쉬면 성배는 차오르나, 쓰러진 자도 다시 일어납니다.”",
    description:
      "잿불로 데운 성배와 차가운 푸른 성배가 순례자의 숨을 잇는다. 죽음은 지닌 잿불을 땅에 떨어뜨리지만, 한 번 열어젖힌 빗장과 지름길만큼은 어둠 속에서도 영원히 닫히지 않는다.",
  },
  {
    roman: "III",
    title: "어둠 속의 선택",
    latin: "LIGHT OR SHADOW",
    quote: "“빛을 나누면 길이 열리나, 빛을 좇는 것들도 함께 다가옵니다.”",
    description:
      "검으로 베는 것만이 유일한 답은 아니다. 도약으로 파문과 용암을 건너고, 산과 배의 함정 위로 적을 이끌며, 때로는 꺼져 가는 이에게 작은 등불을 나누어 어둠을 건넌다.",
  },
];

export const RELIC_SHOWCASE = [
  {
    id: "lordblade",
    name: "집행관의 흑검",
    kind: "성물 · 검",
    desc: "꺼지지 않는 잿불이 칼날 깊숙이 스며든 성전 집행관의 검.",
  },
  {
    id: "odranmaul",
    name: "오드란의 종망치",
    kind: "유품 · 둔기",
    desc: "종을 치기 위해서가 아니라, 종을 치러 오는 자를 막기 위해 벼려진 망치.",
  },
  {
    id: "fang",
    name: "아스카라의 송곳니",
    kind: "유물 · 대검",
    desc: "요람 곁에 떨어져 있던 부러진 이빨. 쥐고 있으면 아주 천천히 숨 쉬는 소리가 들린다.",
  },
  {
    id: "flask",
    name: "재의 성배",
    kind: "성수",
    desc: "꺼져 가는 잿불로 데운 따뜻한 성수. 성소에 머물 때마다 다시 채워진다.",
  },
  {
    id: "flaskfp",
    name: "푸른 성배",
    kind: "성수",
    desc: "기도와 집중을 되살리는 차가운 성수. 기적을 부르는 순례자의 샘.",
  },
  {
    id: "emberA",
    name: "회랑의 잿불",
    kind: "불씨",
    desc: "침묵의 회랑 깊은 곳에서 되찾은 첫 번째 잿불. 손에 쥐면 아직 따뜻하다.",
  },
  {
    id: "obsidian",
    name: "흑요석 검",
    kind: "유물 · 검",
    desc: "거울 갱도의 검은 유리로 깎아 낸 날카로운 칼날.",
  },
  {
    id: "halo",
    name: "해무리 반지",
    kind: "유품 · 부적",
    desc: "안개 낀 바다에서 돌아온 배의 갑판에 남아 있던 낡은 황동 반지.",
  },
];
