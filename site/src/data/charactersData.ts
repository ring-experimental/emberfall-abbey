export interface CharacterEntry {
  id: string;
  realm: string;
  name: string;
  epithet: string;
  englishName: string;
  portrait: string;
  accentHex: string;
  quote: string;
  lore: string;
  whisper: string;
}

export const CHARACTERS: CharacterEntry[] = [
  {
    id: "adel",
    realm: "순례자의 성소",
    name: "수녀 아델",
    epithet: "꺼지지 않는 등불지기",
    englishName: "SISTER ADEL",
    portrait: "./art/npc-adel.jpg",
    accentHex: "#e6a86a",
    quote: "“…눈을 뜨셨군요, 재의 순례자여. 바다가 당신을 돌려보냈습니다.”",
    lore: "무너진 성소에서 홀로 불씨를 지키는 수녀. 떠나간 이들의 이름을 성가에 기록하며, 바다에서 돌아온 순례자가 꺼져 가는 수도원의 진실에 다가가도록 조용히 등불을 건넨다.",
    whisper: "“재는 식어도, 노래는 남으니까요.”",
  },
  {
    id: "aurel",
    realm: "잿불 수도원",
    name: "성 아우렐",
    epithet: "걷는 석상",
    englishName: "SAINT AUREL",
    portrait: "./art/boss-aurel.jpg",
    accentHex: "#e07b39",
    quote: "“성 아우렐은 한때 우리 모두를 품었던 분입니다. 부디… 쉬게 해 주세요.”",
    lore: "해가 지는 내진의 창 아래 서 있던 거대한 석상. 불이 꺼지던 밤, 빈 관절 사이로 희미한 잿불이 스며들며 돌로 깎인 성인이 스스로 걸음을 떼기 시작했다.",
    whisper: "석상이 지켜 온 것이 정말 기도였는지는, 무너진 바닥만이 알고 있다.",
  },
  {
    id: "odran",
    realm: "가라앉은 종루",
    name: "오드란",
    epithet: "종지기",
    englishName: "BELL-KEEPER ODRAN",
    portrait: "./art/boss-odran.jpg",
    accentHex: "#6ba7d4",
    quote: "“종지기 오드란은 그날 밤 끝내 종을 울리지 않았습니다. 모두 그가 도망쳤다고 했지요.”",
    lore: "깨진 청동 종을 머리에 쓰고, 종추로 벼려 낸 거대한 망치를 쥔 침묵의 파수꾼. 차가운 물이 고인 지하 종루의 가장 깊은 곳에서, 그는 지금도 누군가 종을 울리지 못하도록 길을 가로막고 있다.",
    whisper: "그가 막고 있는 것은 문이 아니라, 소리다.",
  },
  {
    id: "askara",
    realm: "불의 요람",
    name: "아스카라",
    epithet: "요람의 어미",
    englishName: "ASKARA",
    portrait: "./art/boss-askara.jpg",
    accentHex: "#f05a28",
    quote: "“종의 바닥에서 더운 바람이 올라온다고 합니다. 누군가 숨을 쉬고 있는 것처럼요.”",
    lore: "깊은 화산 분화구의 가장 아래, 식지 않는 용암과 흰 연기 속에 몸을 웅크린 고대의 용. 빈 석조 요람 곁을 지키며, 잃어버린 따스한 불씨를 찾아 긴 잠에서 깨어났다.",
    whisper: "종소리는 산을 깨우려던 것이 아니라, 재우려던 자장가였을지도 모른다.",
  },
  {
    id: "captain",
    realm: "해무리호",
    name: "이안 해로",
    epithet: "새벽을 멈춘 선장",
    englishName: "CAPTAIN IAN HARROW",
    portrait: "./art/boss-captain.jpg",
    accentHex: "#38b6ff",
    quote: "“수도원의 불이 꺼졌다. 뱃머리를 어디로 두어야 할지 모르겠다.”",
    lore: "폭풍우 밤바다에 갇힌 유령 여객선 해무리호의 선장. 입항하는 날에만 차던 예도를 손에 쥔 채, 거대한 황동 해무리 고리 아래에서 끝내 오지 않는 새벽을 붙들고 서 있다.",
    whisper: "아무도 잃지 않으려던 밤은, 끝내 모든 승객을 안개 속에 가두었다.",
  },
  {
    id: "rowen",
    realm: "해무리호",
    name: "악장 로웬",
    epithet: "끝나지 않는 앙코르",
    englishName: "MAESTRO ROWEN",
    portrait: "./art/boss-rowen.jpg",
    accentHex: "#66c2ff",
    quote: "“오늘 밤의 지휘는 로웬. 앙코르가 끝날 때까지 자리를 뜨지 마십시오.”",
    lore: "바닷물이 차오른 대연회장의 무대 위에서 갈라진 도자기 가면 너머로 지휘봉을 드는 유령 악장. 객석은 오래전에 비었지만, 마지막 연주는 아직 끝나지 않았다.",
    whisper: "은빛 지휘봉이 내려오는 순간, 젖은 바닥에 푸른 선율이 흐른다.",
  },
  {
    id: "hakon",
    realm: "불의 요람",
    name: "하콘",
    epithet: "단야장 장인",
    englishName: "FORGEMAN HAKON",
    portrait: "./art/boss-hakon.jpg",
    accentHex: "#ff6d30",
    quote: "“쇠를 두드리던 사람은 마지막에 쇠처럼 식어야 한다고 하셨는데.”",
    lore: "성 아우렐의 석상을 벼려 낸 전설의 대장장이. 수도원을 떠나 산 밑의 깊은 단조대로 내려간 뒤, 결코 식지 않는 망치를 쥔 채 누군가 산의 비밀에 닿는 것을 막아 섰다.",
    whisper: "그가 비워 두려 했던 관절에 불씨가 채워진 밤, 장인은 산으로 사라졌다.",
  },
  {
    id: "moth",
    realm: "미답의 종탑",
    name: "빛을 먹는 것",
    epithet: "유리 날개의 그림자",
    englishName: "THE MOTH",
    portrait: "./art/boss-moth.jpg",
    accentHex: "#d9b45b",
    quote: "“흰 가루가 짙어질수록, 종소리는 멀어집니다.”",
    lore: "얼어붙은 바다 너머 수백 개의 촛불이 불러들인 기괴하고도 성스러운 그림자. 어둠 속에서는 모습조차 보이지 않으나, 불빛에 닿는 순간 성당의 스테인드글라스 같은 날개가 고요히 펼쳐진다.",
    whisper: "빛을 아낄 것인가, 어둠을 밝힐 것인가.",
  },
];
