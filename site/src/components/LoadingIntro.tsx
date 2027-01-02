import { useEffect, useState } from "react";

interface LoadingIntroProps {
  onDone: () => void;
}

export function LoadingIntro({ onDone }: LoadingIntroProps) {
  const [progress, setProgress] = useState(0);
  const [fading, setFading] = useState(false);

  useEffect(() => {
    const start = performance.now();
    const duration = 1550;
    let raf = 0;

    const tick = (now: number) => {
      const t = Math.min(1, (now - start) / duration);
      // Ease out cubic
      const eased = 1 - Math.pow(1 - t, 3);
      setProgress(Math.round(eased * 100));
      if (t < 1) {
        raf = requestAnimationFrame(tick);
      } else {
        setFading(true);
        setTimeout(onDone, 620);
      }
    };

    raf = requestAnimationFrame(tick);
    return () => cancelAnimationFrame(raf);
  }, [onDone]);

  const skip = () => {
    if (!fading) {
      setProgress(100);
      setFading(true);
      setTimeout(onDone, 360);
    }
  };

  return (
    <div
      onClick={skip}
      role="status"
      aria-label="잿불 수도원 불러오는 중"
      className={`fixed inset-0 z-[100] flex cursor-pointer flex-col items-center justify-center bg-[#060608] transition-opacity duration-700 ${
        fading ? "pointer-events-none opacity-0" : "opacity-100"
      }`}
    >
      <div className="pointer-events-none absolute inset-0 bg-[radial-gradient(circle_at_50%_45%,rgba(224,123,57,0.12)_0%,transparent_58%)]" />

      <div className="relative flex flex-col items-center">
        {/* Subtle eclipse ring SVG framing crest */}
        <div className="relative flex h-44 w-44 items-center justify-center sm:h-52 sm:w-52">
          <svg
            className="absolute inset-0 h-full w-full -rotate-90"
            viewBox="0 0 200 200"
          >
            <circle
              cx="100"
              cy="100"
              r="92"
              fill="none"
              stroke="rgba(197, 161, 110, 0.14)"
              strokeWidth="1"
            />
            <circle
              cx="100"
              cy="100"
              r="92"
              fill="none"
              stroke="url(#introGold)"
              strokeWidth="1.6"
              strokeLinecap="round"
              strokeDasharray={2 * Math.PI * 92}
              strokeDashoffset={2 * Math.PI * 92 * (1 - progress / 100)}
              style={{ transition: "stroke-dashoffset 80ms linear" }}
            />
            <defs>
              <linearGradient id="introGold" x1="0%" y1="0%" x2="100%" y2="100%">
                <stop offset="0%" stopColor="#c5a16e" />
                <stop offset="60%" stopColor="#e07b39" />
                <stop offset="100%" stopColor="#fff0cf" />
              </linearGradient>
            </defs>
          </svg>
          <img
            src="./art/crest-emberfall.jpg"
            alt="잿불 수도원 문장"
            className="crest-mask h-36 w-36 object-contain opacity-95 sm:h-40 sm:w-40"
          />
        </div>

        <p className="font-display mt-7 text-[11px] tracking-[0.42em] text-[#c5a16e]/80 uppercase">
          Emberfall Abbey
        </p>
        <h2 className="font-serif-kr mt-2 text-2xl font-light tracking-[0.22em] text-[#ede6d8] sm:text-3xl">
          잿불 수도원
        </h2>
        <p className="font-serif-kr mt-4 text-xs tracking-[0.14em] text-[#9c9284]">
          “재는 식어도, 노래는 남는다.”
        </p>

        <div className="mt-8 flex w-48 items-center gap-3">
          <div className="h-[1px] flex-1 bg-[#c5a16e]/20">
            <div
              className="h-full bg-gradient-to-r from-[#c5a16e] to-[#e07b39]"
              style={{ width: `${progress}%` }}
            />
          </div>
          <span className="font-display w-9 text-right text-[10px] tracking-[0.16em] text-[#c5a16e]">
            {progress}%
          </span>
        </div>

        <span className="mt-5 text-[10px] tracking-[0.25em] text-[#6d665c]">
          화면을 누르면 바로 입장합니다
        </span>
      </div>
    </div>
  );
}
