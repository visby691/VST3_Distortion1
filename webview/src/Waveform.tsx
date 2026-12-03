import { useEffect, useRef } from 'react';

export default function Waveform() {
  const containerRef = useRef<HTMLDivElement>(null);
  const canvasRef = useRef<HTMLCanvasElement>(null);

  useEffect(() => {
    const container = containerRef.current;
    const canvas = canvasRef.current;
    if (!container || !canvas) return;

    // 親要素のサイズに合わせてCanvas解像度を更新
    const updateSize = () => {
      const dpr = window.devicePixelRatio || 1;
      const width = container.clientWidth;
      const height = container.clientHeight;
      canvas.width = Math.floor(width * dpr);
      canvas.height = Math.floor(height * dpr);

      const ctx = canvas.getContext('2d');
      if (ctx) {
        ctx.setTransform(dpr, 0, 0, dpr, 0, 0);
        // 初期状態（無音時）のセンターラインを描画
        ctx.clearRect(0, 0, width, height);
        ctx.beginPath();
        ctx.strokeStyle = '#0ea5e9';
        ctx.lineWidth = 1.75;
        ctx.moveTo(0, height / 2);
        ctx.lineTo(width, height / 2);
        ctx.stroke();
      }
    };

    updateSize();
    const observer = new ResizeObserver(updateSize);
    observer.observe(container);

    const juceBackend = (window as any).__JUCE__?.backend;
    if (!juceBackend) {
      return () => observer.disconnect();
    }

    const subscription = juceBackend.addEventListener('waveformUpdate', (waveData: unknown) => {
      if (!Array.isArray(waveData) || waveData.length === 0) return;
      const ctx = canvas.getContext('2d');
      if (!ctx) return;

      const width = container.clientWidth;
      const height = container.clientHeight;
      const centerY = height / 2;

      ctx.clearRect(0, 0, width, height);

      // 波形パスを作成
      ctx.beginPath();
      const sliceWidth = width / (waveData.length - 1);
      for (let i = 0; i < waveData.length; i++) {
        const sample = Math.max(-1, Math.min(1, Number(waveData[i]) * 0.9));
        const x = i * sliceWidth;
        const y = centerY - sample * (centerY * 0.88);
        if (i === 0) ctx.moveTo(x, y);
        else ctx.lineTo(x, y);
      }

      ctx.strokeStyle = '#0ea5e9';
      ctx.lineWidth = 1.75;
      ctx.lineJoin = 'round';
      ctx.stroke();

      // 波形の内側をうっすら塗る
      ctx.lineTo(width, centerY);
      ctx.lineTo(0, centerY);
      ctx.closePath();
      ctx.fillStyle = 'rgba(14, 165, 233, 0.10)';
      ctx.fill();
    });

    return () => {
      observer.disconnect();
      try {
        if (typeof subscription === 'function') {
          subscription();
        } else if (typeof juceBackend.removeEventListener === 'function') {
          juceBackend.removeEventListener('waveformUpdate', subscription);
        }
      } catch (e) {
        console.error('Cleanup failed:', e);
      }
    };
  }, []);

  return (
    <div ref={containerRef} className="w-full h-full relative">
      {/* 薄いグリッド線（+0.5 / 0 / -0.5） */}
      <div className="absolute inset-x-0 top-1/4 h-px bg-stone-900/5 pointer-events-none" />
      <div className="absolute inset-x-0 top-1/2 h-px bg-stone-900/15 pointer-events-none" />
      <div className="absolute inset-x-0 top-3/4 h-px bg-stone-900/5 pointer-events-none" />
      <canvas ref={canvasRef} className="w-full h-full block" />
    </div>
  );
}