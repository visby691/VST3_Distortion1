export function getSliderState(name: string): {
  getNormalisedValue(): number;
  getScaledValue(): number;
  setNormalisedValue(value: number): void;
  sliderDragStarted(): void;
  sliderDragEnded(): void;
  valueChangedEvent: {
    addListener(callback: () => void): number;
    removeListener(id: number): void;
  };
  propertiesChangedEvent: {
    addListener(callback: () => void): number;
    removeListener(id: number): void;
  };
  properties: {
    start: number;
    end: number;
    skew: number;
    name: string;
    label: string;
    numSteps: number;
    interval: number;
    parameterIndex: number;
  };
};

export function getToggleState(name: string): {
  getValue(): boolean;
  setValue(value: boolean): void;
  valueChangedEvent: {
    addListener(callback: () => void): number;
    removeListener(id: number): void;
  };
};

export function getComboBoxState(name: string): {
  getChoiceIndex(): number;
  setChoiceIndex(index: number): void;
  valueChangedEvent: {
    addListener(callback: () => void): number;
    removeListener(id: number): void;
  };
  properties: {
    choices: string[];
    name: string;
  };
};