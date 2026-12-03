import { useState, useEffect, useRef } from 'react';
import './index.css';
import Waveform from './Waveform';
import { RotaryKnob } from './components/ui/RotaryKnob';
import * as Juce from './juce/index.js';

const CLIP_MODES = ['SOFT', 'HARD'];
const SYMMETRIC_MODES = ['SYM', 'ASYM'];
const OS_MODES = ['OFF', '2x', '4x', '8x'];

function App() {
  const driveState = useRef(Juce.getSliderState('drive'));
  const mixState = useRef(Juce.getSliderState('mix'));
  const clipModeState = useRef(Juce.getComboBoxState('clipMode'));
  const symmetricState = useRef(Juce.getComboBoxState('symmetricMode'));
  const oversamplingState = useRef(Juce.getComboBoxState('oversampling'));
  const bypassState = useRef(Juce.getToggleState('bypass'));

  const [driveNorm, setDriveNorm] = useState<number>(driveState.current.getNormalisedValue());
  const [driveDisplay, setDriveDisplay] = useState<number>(driveState.current.getScaledValue());

  const [mixNorm, setMixNorm] = useState<number>(mixState.current.getNormalisedValue());
  const [mixDisplay, setMixDisplay] = useState<number>(mixState.current.getScaledValue());

  const [clipMode, setClipMode] = useState<number>(clipModeState.current.getChoiceIndex());
  const [symmetric, setSymmetric] = useState<number>(symmetricState.current.getChoiceIndex());
  const [oversampling, setOversampling] = useState<number>(oversamplingState.current.getChoiceIndex());
  const [bypass, setBypass] = useState<boolean>(bypassState.current.getValue());

  useEffect(() => {
    const driveId = driveState.current.valueChangedEvent.addListener(() => {
      setDriveNorm(driveState.current.getNormalisedValue());
      setDriveDisplay(driveState.current.getScaledValue());
    });
    const mixId = mixState.current.valueChangedEvent.addListener(() => {
      setMixNorm(mixState.current.getNormalisedValue());
      setMixDisplay(mixState.current.getScaledValue());
    });
    const clipId = clipModeState.current.valueChangedEvent.addListener(() => {
      setClipMode(clipModeState.current.getChoiceIndex());
    });
    const symId = symmetricState.current.valueChangedEvent.addListener(() => {
      setSymmetric(symmetricState.current.getChoiceIndex());
    });
    const osId = oversamplingState.current.valueChangedEvent.addListener(() => {
      setOversampling(oversamplingState.current.getChoiceIndex());
    });
    const bypassId = bypassState.current.valueChangedEvent.addListener(() => {
      setBypass(bypassState.current.getValue());
    });

    return () => {
      driveState.current.valueChangedEvent.removeListener(driveId);
      mixState.current.valueChangedEvent.removeListener(mixId);
      clipModeState.current.valueChangedEvent.removeListener(clipId);
      symmetricState.current.valueChangedEvent.removeListener(symId);
      oversamplingState.current.valueChangedEvent.removeListener(osId);
      bypassState.current.valueChangedEvent.removeListener(bypassId);
    };
  }, []);

  return (
    <div className="w-screen h-screen bg-[#f4f3ef] text-stone-900 flex flex-col overflow-hidden select-none font-sans">

      {/* トップバー */}
      <header className="h-9 px-4 bg-[#eae8e1] border-b border-stone-300/80 flex items-center justify-between shrink-0">
        <span className="text-xs font-bold tracking-[0.2em] text-stone-800">
          DISTORTION 1
        </span>
        <span className="text-[10px] font-mono tracking-widest text-stone-500">
          {CLIP_MODES[clipMode]} / {SYMMETRIC_MODES[symmetric]} / OS {OS_MODES[oversampling]}
        </span>
      </header>

      {/* メインエリア（min-h-0 で footer の押し出しを防止） */}
      <main className={`flex-1 min-h-0 flex flex-col justify-between p-4 gap-3 transition-opacity duration-150 ${bypass ? 'opacity-40' : 'opacity-100'}`}>

        {/* 波形エリア（コンパクトに収める） */}
        <div className="w-full flex-1 min-h-0 bg-white rounded-sm border border-stone-300/80 shadow-inner overflow-hidden">
          <Waveform />
        </div>

        {/* メインノブ */}
        <div className="flex items-center justify-center gap-16 shrink-0 pt-1">
          <RotaryKnob
            label="DRIVE"
            value={driveNorm}
            displayValue={driveDisplay.toFixed(1)}
            defaultValue={0}
            size={84}
            accentColor="#0ea5e9"
            onDragStart={() => driveState.current.sliderDragStarted()}
            onDragEnd={() => driveState.current.sliderDragEnded()}
            onChange={(norm) => {
              setDriveNorm(norm);
              driveState.current.setNormalisedValue(norm);
              setDriveDisplay(driveState.current.getScaledValue());
            }}
          />

          <RotaryKnob
            label="MIX"
            value={mixNorm}
            displayValue={`${Math.round(mixDisplay)}%`}
            defaultValue={1}
            size={68}
            accentColor="#1c1917"
            onDragStart={() => mixState.current.sliderDragStarted()}
            onDragEnd={() => mixState.current.sliderDragEnded()}
            onChange={(norm) => {
              setMixNorm(norm);
              mixState.current.setNormalisedValue(norm);
              setMixDisplay(mixState.current.getScaledValue());
            }}
          />
        </div>
      </main>

      {/* ボトムバー */}
      <footer className="h-11 px-4 bg-[#eae8e1] border-t border-stone-300/80 flex items-center justify-between shrink-0 text-xs">

        {/* 左側：Clip Mode & Symmetry */}
        <div className="flex items-center gap-3.5">
          <div className="flex items-center gap-1.5">
            <span className="text-[10px] font-bold tracking-widest text-stone-500">CLIP</span>
            <div className="flex bg-stone-300/70 p-0.5 rounded-sm">
              {CLIP_MODES.map((label, idx) => (
                <button
                  key={label}
                  onClick={() => {
                    setClipMode(idx);
                    clipModeState.current.setChoiceIndex(idx);
                  }}
                  className={`px-2 py-0.5 rounded-[2px] text-[10px] font-semibold tracking-wider transition-colors ${
                    clipMode === idx
                      ? 'bg-stone-900 text-white'
                      : 'text-stone-600 hover:text-stone-900'
                  }`}
                >
                  {label}
                </button>
              ))}
            </div>
          </div>

          <div className="flex items-center gap-1.5">
            <span className="text-[10px] font-bold tracking-widest text-stone-500">SYM</span>
            <div className="flex bg-stone-300/70 p-0.5 rounded-sm">
              {SYMMETRIC_MODES.map((label, idx) => (
                <button
                  key={label}
                  onClick={() => {
                    setSymmetric(idx);
                    symmetricState.current.setChoiceIndex(idx);
                  }}
                  className={`px-2 py-0.5 rounded-[2px] text-[10px] font-semibold tracking-wider transition-colors ${
                    symmetric === idx
                      ? 'bg-stone-900 text-white'
                      : 'text-stone-600 hover:text-stone-900'
                  }`}
                >
                  {label}
                </button>
              ))}
            </div>
          </div>
        </div>

        {/* 右側：Oversampling & Bypass */}
        <div className="flex items-center gap-3.5">
          <div className="flex items-center gap-1.5">
            <span className="text-[10px] font-bold tracking-widest text-stone-500">OS</span>
            <div className="flex bg-stone-300/70 p-0.5 rounded-sm">
              {OS_MODES.map((label, idx) => (
                <button
                  key={label}
                  onClick={() => {
                    setOversampling(idx);
                    oversamplingState.current.setChoiceIndex(idx);
                  }}
                  className={`px-1.5 py-0.5 rounded-[2px] text-[10px] font-mono transition-colors ${
                    oversampling === idx
                      ? 'bg-stone-900 text-white'
                      : 'text-stone-600 hover:text-stone-900'
                  }`}
                >
                  {label}
                </button>
              ))}
            </div>
          </div>

          <div className="w-px h-4 bg-stone-300" />

          <button
            onClick={() => {
              const next = !bypass;
              setBypass(next);
              bypassState.current.setValue(next);
            }}
            className={`px-2.5 py-0.5 rounded-sm border text-[10px] font-mono font-semibold tracking-wider transition-colors ${
              bypass
                ? 'bg-stone-200 border-stone-400 text-stone-500'
                : 'bg-[#0ea5e9] border-[#0ea5e9] text-white'
            }`}
          >
            {bypass ? 'BYPASS' : 'ACTIVE'}
          </button>
        </div>

      </footer>
    </div>
  );
}

export default App;