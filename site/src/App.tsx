import { useCallback, useEffect, useState } from "react";
import { Header } from "./components/Header";
import { SideIndicator } from "./components/SideIndicator";
import { HeroSection } from "./components/HeroSection";
import { PrologueSection } from "./components/PrologueSection";
import { WorldSection } from "./components/WorldSection";
import { CharactersSection } from "./components/CharactersSection";
import { CombatSection } from "./components/CombatSection";
import { MediaSection } from "./components/MediaSection";
import { MediaModal } from "./components/MediaModal";
import { FooterSection } from "./components/FooterSection";
import { LoadingIntro } from "./components/LoadingIntro";
import { EmberParticles } from "./components/EmberParticles";
import { useFullpageSnap } from "./hooks/useFullpageSnap";
import { STAGES, type StageEntry } from "./data/worldData";
import { MEDIA_ITEMS, type MediaItem } from "./data/mediaData";

const SECTION_IDS = ["hero", "prologue", "world", "characters", "combat", "media"];

export function App() {
  const [introDone, setIntroDone] = useState(false);
  const [activeSection, setActiveSection] = useState("hero");
  const [soundOn, setSoundOn] = useState(false);
  const [activeStageId, setActiveStageId] = useState<StageEntry["id"]>("abbey");
  const [modalMedia, setModalMedia] = useState<MediaItem | null>(null);

  const activeStage = STAGES.find((s) => s.id === activeStageId) ?? STAGES[0];
  const particleColor =
    activeSection === "world" ? activeStage.accentHex : "#e07b39";

  useFullpageSnap({
    sectionIds: SECTION_IDS,
    disabled: !introDone || Boolean(modalMedia),
    onActiveChange: setActiveSection,
  });

  useEffect(() => {
    let raf = 0;
    const updateActive = () => {
      const probeY = window.innerHeight * 0.35;
      let current = SECTION_IDS[0];
      for (const id of SECTION_IDS) {
        const el = document.getElementById(id);
        if (!el) continue;
        const rect = el.getBoundingClientRect();
        if (rect.top <= probeY) {
          current = id;
        }
      }
      setActiveSection(current);
    };

    const onScroll = () => {
      cancelAnimationFrame(raf);
      raf = requestAnimationFrame(updateActive);
    };

    updateActive();
    window.addEventListener("scroll", onScroll, { passive: true });
    window.addEventListener("resize", onScroll, { passive: true });
    return () => {
      cancelAnimationFrame(raf);
      window.removeEventListener("scroll", onScroll);
      window.removeEventListener("resize", onScroll);
    };
  }, []);

  const navigateTo = useCallback((id: string) => {
    const el = document.getElementById(id);
    if (el) {
      el.scrollIntoView({ behavior: "smooth", block: "start" });
    }
  }, []);

  const handleSelectStageFromHero = useCallback((id: StageEntry["id"]) => {
    setActiveStageId(id);
    const el = document.getElementById("world");
    if (el) el.scrollIntoView({ behavior: "smooth", block: "start" });
  }, []);

  const handleOpenTrailer = useCallback(() => {
    setModalMedia(MEDIA_ITEMS[0]);
  }, []);

  const cycleModal = useCallback(
    (delta: number) => {
      if (!modalMedia) return;
      const idx = MEDIA_ITEMS.findIndex((m) => m.id === modalMedia.id);
      if (idx === -1) return;
      const next = (idx + delta + MEDIA_ITEMS.length) % MEDIA_ITEMS.length;
      setModalMedia(MEDIA_ITEMS[next]);
    },
    [modalMedia]
  );

  return (
    <div className="relative min-h-screen bg-[#070709] text-[#ede6d8]">
      {!introDone && <LoadingIntro onDone={() => setIntroDone(true)} />}

      <div className="film-grain" aria-hidden="true" />
      <EmberParticles accentHex={particleColor} density={42} />

      <Header
        activeSection={activeSection}
        soundOn={soundOn}
        onToggleSound={() => setSoundOn((v) => !v)}
        onOpenTrailer={handleOpenTrailer}
        onNavigate={navigateTo}
      />

      <SideIndicator
        activeSection={activeSection}
        accentHex={particleColor}
        onNavigate={navigateTo}
      />

      <main>
        <HeroSection
          soundOn={soundOn}
          onToggleSound={() => setSoundOn((v) => !v)}
          onOpenTrailer={handleOpenTrailer}
          onSelectStage={handleSelectStageFromHero}
          onNavigate={navigateTo}
        />

        <PrologueSection />

        <WorldSection
          activeStageId={activeStageId}
          onChangeStage={setActiveStageId}
          onOpenTrailer={handleOpenTrailer}
        />

        <CharactersSection />

        <CombatSection />

        <MediaSection onOpenMedia={setModalMedia} />
      </main>

      <FooterSection onOpenTrailer={handleOpenTrailer} onNavigate={navigateTo} />

      <MediaModal
        item={modalMedia}
        onClose={() => setModalMedia(null)}
        onPrev={() => cycleModal(-1)}
        onNext={() => cycleModal(1)}
      />
    </div>
  );
}

export default App;
