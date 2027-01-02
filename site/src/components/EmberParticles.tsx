import { useEffect, useRef } from "react";

interface EmberParticlesProps {
  accentHex?: string;
  density?: number;
}

interface Particle {
  x: number;
  y: number;
  vx: number;
  vy: number;
  r: number;
  alpha: number;
  phase: number;
  isBright: boolean;
}

function hexToRgb(hex: string): [number, number, number] {
  const clean = hex.replace("#", "");
  if (clean.length !== 6) return [224, 123, 57];
  const n = parseInt(clean, 16);
  return [(n >> 16) & 255, (n >> 8) & 255, n & 255];
}

export function EmberParticles({
  accentHex = "#e07b39",
  density = 46,
}: EmberParticlesProps) {
  const canvasRef = useRef<HTMLCanvasElement | null>(null);
  const colorRef = useRef<[number, number, number]>(hexToRgb(accentHex));

  useEffect(() => {
    colorRef.current = hexToRgb(accentHex);
  }, [accentHex]);

  useEffect(() => {
    const canvas = canvasRef.current;
    if (!canvas) return;
    const ctx = canvas.getContext("2d");
    if (!ctx) return;

    let w = (canvas.width = window.innerWidth);
    let h = (canvas.height = window.innerHeight);
    let raf = 0;

    const particles: Particle[] = Array.from({ length: density }, () => ({
      x: Math.random() * w,
      y: Math.random() * h,
      vx: (Math.random() - 0.4) * 0.35,
      vy: -(0.22 + Math.random() * 0.65),
      r: 0.7 + Math.random() * 2.0,
      alpha: 0.16 + Math.random() * 0.55,
      phase: Math.random() * Math.PI * 2,
      isBright: Math.random() > 0.7,
    }));

    const onResize = () => {
      w = canvas.width = window.innerWidth;
      h = canvas.height = window.innerHeight;
    };
    window.addEventListener("resize", onResize);

    const draw = (time: number) => {
      ctx.clearRect(0, 0, w, h);
      const [cr, cg, cb] = colorRef.current;

      for (const p of particles) {
        p.x += p.vx + Math.sin(time * 0.0008 + p.phase) * 0.25;
        p.y += p.vy;
        if (p.y < -20) {
          p.y = h + 16;
          p.x = Math.random() * w;
        }
        if (p.x < -20) p.x = w + 16;
        if (p.x > w + 20) p.x = -16;

        const flicker = 0.72 + Math.sin(time * 0.003 + p.phase * 3) * 0.28;
        const a = p.alpha * flicker;

        if (p.isBright) {
          const grad = ctx.createRadialGradient(p.x, p.y, 0, p.x, p.y, p.r * 4.5);
          grad.addColorStop(0, `rgba(255, 232, 198, ${a})`);
          grad.addColorStop(0.35, `rgba(${cr}, ${cg}, ${cb}, ${a * 0.65})`);
          grad.addColorStop(1, `rgba(${cr}, ${cg}, ${cb}, 0)`);
          ctx.fillStyle = grad;
          ctx.beginPath();
          ctx.arc(p.x, p.y, p.r * 4.5, 0, Math.PI * 2);
          ctx.fill();
        } else {
          ctx.fillStyle = `rgba(${cr}, ${cg}, ${cb}, ${a * 0.55})`;
          ctx.beginPath();
          ctx.arc(p.x, p.y, p.r, 0, Math.PI * 2);
          ctx.fill();
        }
      }

      raf = requestAnimationFrame(draw);
    };

    raf = requestAnimationFrame(draw);
    return () => {
      cancelAnimationFrame(raf);
      window.removeEventListener("resize", onResize);
    };
  }, [density]);

  return (
    <canvas
      ref={canvasRef}
      aria-hidden="true"
      className="pointer-events-none fixed inset-0 z-20 opacity-85"
    />
  );
}
