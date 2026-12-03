import React, { useRef, useState } from 'react';

interface RotaryKnobProps {
  label: string;
  value: number;         // 0.0 〜 1.0
  displayValue: string;
  defaultValue?: number;
  size?: number;
  accentColor?: string;
  onChange: (newNormValue: number) => void;
  onDragStart?: () => void;
  onDragEnd?: () => void;
}

const TICK_COUNT = 21;

export const RotaryKnob: React.FC<RotaryKnobProps> = ({
  label,
  value,
  displayValue,
  defaultValue = 0,
  size = 88,
  accentColor = '#0ea5e9',
  onChange,
  onDragStart,
  onDragEnd,
}) => {
  const [isDragging, setIsDragging] = useState(false);
  const startYRef = useRef(0);
  const startValRef = useRef(0);

  const clamped = Math.max(0, Math.min(1, value));
  const center = size / 2;
  const strokeWidth = 3;
  const ringRadius = size / 2 - 8;
  const knobRadius = ringRadius - 7;

  const circumference = 2 * Math.PI * ringRadius;
  const arcLength = circumference * 0.75;
  const dashOffset = arcLength * (1 - clamped);
  const angle = -135 + clamped * 270;

  const handlePointerDown = (e: React.PointerEvent<HTMLDivElement>) => {
    e.currentTarget.setPointerCapture(e.pointerId);
    setIsDragging(true);
    startYRef.current = e.clientY;
    startValRef.current = clamped;
    onDragStart?.();
  };

  const handlePointerMove = (e: React.PointerEvent<HTMLDivElement>) => {
    if (!isDragging) return;
    const deltaY = startYRef.current - e.clientY;
    const sensitivity = e.shiftKey ? 0.0012 : 0.005;
    const nextVal = Math.max(0, Math.min(1, startValRef.current + deltaY * sensitivity));
    onChange(nextVal);
  };

  const handlePointerUp = (e: React.PointerEvent<HTMLDivElement>) => {
    if (!isDragging) return;
    e.currentTarget.releasePointerCapture(e.pointerId);
    setIsDragging(false);
    onDragEnd?.();
  };

  const handleDoubleClick = () => {
    onDragStart?.();
    onChange(defaultValue);
    onDragEnd?.();
  };

  return (
    <div className="flex flex-col items-center gap-1 select-none">
      <div
        className="relative cursor-ns-resize"
        style={{ width: size, height: size }}
        onPointerDown={handlePointerDown}
        onPointerMove={handlePointerMove}
        onPointerUp={handlePointerUp}
        onDoubleClick={handleDoubleClick}
        title="Drag up/down (Shift: fine tune, Double-click: reset)"
      >
        <svg width={size} height={size} className="overflow-visible">
          {/* 外周の目盛り */}
          {Array.from({ length: TICK_COUNT }).map((_, i) => {
            const tickAngle = -135 + (i / (TICK_COUNT - 1)) * 270;
            const isMajor = i === 0 || i === (TICK_COUNT - 1) / 2 || i === TICK_COUNT - 1;
            return (
              <line
                key={i}
                x1={center}
                y1={2}
                x2={center}
                y2={isMajor ? 6 : 4.5}
                stroke={isMajor ? '#78716c' : '#d6d3d1'}
                strokeWidth={isMajor ? 1.5 : 1}
                transform={`rotate(${tickAngle} ${center} ${center})`}
              />
            );
          })}

          {/* 背景トラック */}
          <circle
            cx={center}
            cy={center}
            r={ringRadius}
            fill="none"
            stroke="#e7e5e4"
            strokeWidth={strokeWidth}
            strokeDasharray={`${arcLength} ${circumference}`}
            strokeLinecap="round"
            transform={`rotate(135 ${center} ${center})`}
          />

          {/* アクティブリング */}
          <circle
            cx={center}
            cy={center}
            r={ringRadius}
            fill="none"
            stroke={accentColor}
            strokeWidth={strokeWidth}
            strokeDasharray={`${arcLength} ${circumference}`}
            strokeDashoffset={dashOffset}
            strokeLinecap="round"
            transform={`rotate(135 ${center} ${center})`}
          />

          {/* ノブ本体（わずかなドロップシャドウで立体感を出す） */}
          <circle
            cx={center}
            cy={center}
            r={knobRadius}
            fill="#ffffff"
            stroke={isDragging ? accentColor : '#d6d3d1'}
            strokeWidth={1.5}
            style={{ filter: 'drop-shadow(0 2px 4px rgba(0, 0, 0, 0.08))' }}
          />

          {/* ポインター */}
          <g transform={`rotate(${angle} ${center} ${center})`}>
            <line
              x1={center}
              y1={center - (knobRadius - 4)}
              x2={center}
              y2={center - (knobRadius - 13)}
              stroke={accentColor}
              strokeWidth={2.5}
              strokeLinecap="round"
            />
          </g>
        </svg>
      </div>

      <div className="flex flex-col items-center leading-tight mt-0.5">
        <span className="text-[11px] font-semibold tracking-[0.14em] text-stone-500">
          {label}
        </span>
        <span className="text-xs font-mono tabular-nums text-stone-900 mt-0.5">
          {displayValue}
        </span>
      </div>
    </div>
  );
};