import type { ParameterId } from '../generated/parameters';
import type {SoundMetadata,LibraryEntry} from '../store/library';
export interface AudioStatus {
  powered: boolean;
  sampleRate: number;
  latencyMs: number;
  transport: 'SharedArrayBuffer' | 'MessagePort';
}
export interface AudioDiagnostics {
  state: string; quality:number; sampleRate: number; baseLatencyMs: number | null; outputLatencyMs: number | null;
  canSelectOutput: boolean; outputId: string; inputConnected: boolean;
  frames: number; quantumGaps: number; eventErrors: number;
  liveCpu:{status:'off'|'warming'|'sampling'|'unavailable';percent:number|null;samples:number;seconds:number};
}
export interface BasicPatch {
  index: number;
  name: string;
  description: string;
  values: Float64Array;
}
export interface AuditionKey { note: number; label: string; shortcut?: string; }
export interface ModulationState {
  revision:number;
  sequence:number;
  mappingRevision:number;
  fxOrder:number[];
  routes:{source:number;destination:number;via:number;curve:number}[];
  macros:{label:string;targets:{destination:number;low:number;high:number}[]}[];
  mappings:{slot:number;parameter:number;cc:number;channel:number;scope:number;low:number;high:number}[];
  ranges:{low:number;high:number}[];
  armed:boolean;
}
export interface SequenceState {
  revision:number;sequence:number;pattern:number;queued:number;entryEnabled:boolean;entryStep:number;
  chord:number[];filled:boolean[];settings:number[];lockParameters:number[];
  steps:{values:number[];notes:number[];count:number;lanes:number[];locks:number[];locked:boolean[]}[];
  recording:boolean;quantize:number;recordErrors:number;songMode:boolean;songLoop:boolean;songPosition:number;songRunning:boolean;
  song:{pattern:number;repeats:number;transpose:number}[];undoCount:number;redoCount:number;
}
export interface PatternChild {
  snapshot:Float64Array;
  stats:{peak:number;rms:number;pre:number;dc:number;pass:boolean;frames:number};
  /** The two actual parent slots within the supplied kept sounds, in crossover order. */
  parentIndices?:[number,number];
}
export interface SelectionResult {children:PatternChild[];parent:PatternChild['stats'];rejected:number;}
export interface TuningInfo {scaleLoaded:boolean;mappingLoaded:boolean;degrees:number;mapSize:number;first:number;last:number;reference:number;frequency:number;mapped:number;external:boolean;}
export interface MtsStatus {status:'disconnected'|'waiting'|'following'|'paused'|'error';name:string;message:string;}
// This interface grows with implemented milestones. There are no fake note,
// pattern, patch or selection methods before their C++ implementations exist.
export interface EngineBridge {
  tuningInfo():Promise<TuningInfo>;
  importTuning(files:{scale?:string;mapping?:string}):Promise<void>;
  resetTuning():Promise<void>;
  connectMtsEsp(key:string):Promise<void>;
  disconnectMtsEsp():void;
  mtsEspStatus():MtsStatus;
  library():Promise<LibraryEntry[]>;
  /** Stamp of the most recently acknowledged sound load or Evolve change. */
  soundStamp():number;
  loadSound(id:string,withPattern:boolean):Promise<SoundMetadata>;
  importDocument(text:string,withPattern:boolean):Promise<SoundMetadata>;
  saveDocument(project:boolean,metadata:SoundMetadata):Promise<LibraryEntry>;
  exportDocument(project:boolean,metadata:SoundMetadata):Promise<Blob>;
  annotateSound(id:string,changes:{favorite?:boolean;rating?:number;lastUsed?:number}):Promise<void>;
  backupLibrary():Promise<Blob>;
  restoreLibrary(bytes:Uint8Array):Promise<number>;
  libraryBackupDue():Promise<boolean>;
  dismissBackupReminder():Promise<void>;
  requestPersistentStorage():Promise<boolean>;
  captureCompare(slot:0|1):Promise<void>;
  recallCompare(slot:0|1):Promise<void>;
  generateSounds(kind:0|1|2,parentB:string,amount:number,locks:number,perParameter:boolean,kept:PatternChild[],progress:(text:string)=>void):Promise<SelectionResult>;
  applySound(child:PatternChild,metadata:SoundMetadata,keep:boolean):Promise<void>;
  enableEvolve(enabled:boolean):Promise<void>;
  benchmark(trials: number, progress: (completed: number, total: number) => void,quick?:boolean): Promise<BenchmarkReport>;
  cancelBenchmark(): void;
  setPower(enabled: boolean): Promise<AudioStatus>;
  setParameter(id: ParameterId, value: number): void;
  beginGesture(id: ParameterId): void;
  endGesture(id: ParameterId): void;
  getPatches(): readonly BasicPatch[];
  getAuditionKeys(): readonly AuditionKey[];
  getKeyboardBank(octave:number):readonly AuditionKey[];
  hold(enabled:boolean):void;
  pitchBend(value:number):void;
  loadPatch(index: number): readonly number[];
  noteOn(note: number, velocity?: number): void;
  noteOff(note: number): void;
  playDemo(): void;
  panic(): void;
  keyboard(code: string, down: boolean): boolean;
  connectMidi(): Promise<readonly {id: string; name: string}[]>;
  selectMidi(id: string): void;
  disconnectMidi(): void;
  audioDiagnostics(): AudioDiagnostics;
  monitorEngineCpu(enabled:boolean):void;
  audioDevices(): Promise<readonly {id:string;name:string;kind:'audioinput'|'audiooutput'}[]>;
  selectAudioOutput(id:string): Promise<void>;
  connectInput(deviceId?:string): Promise<string>;
  disconnectInput(): void;
  readTelemetry(into: Float64Array): boolean;
  dispose(): Promise<void>;
  getModulationState():ModulationState|undefined;
  setRoute(slot:number,source:number,destination:number,via:number,curve:number):void;
  assignModulation(source:number,destination:number):void;
  setMacroTarget(macro:number,slot:number,destination:number,low:number,high:number):void;
  assignMacro(macro:number,destination:number):void;
  setMacroLabel(macro:number,label:string):void;
  learnMidi(parameter:number,perPatch:boolean,omni:boolean,low:number,high:number):void;
  cancelLearn():void;
  removeMapping(slot:number):void;
  setMappingRange(slot:number,low:number,high:number):void;
  exportMappings():Promise<string>;
  importMappings(text:string):Promise<void>;
  moveEffect(from:number,to:number):void;
  getEffectFixtures():readonly {name:string;description:string}[];
  loadEffectFixture(index:number):void;
  transport(command:'play'|'stop'|'restart'|'continue'|'tap'):void;
  getSequenceState():SequenceState|undefined;
  getSequenceFixtures():readonly {name:string;description:string}[];
  loadSequence(index:number):void;
  selectPattern(index:number,boundary:number):void;
  setPatternSetting(pattern:number,field:number,value:number):void;
  editStep(pattern:number,step:number,field:number,value:number):void;
  setStepNote(pattern:number,step:number,slot:number,note:number):void;
  setStepNoteCount(pattern:number,step:number,count:number):void;
  setStepEntry(step:number,enabled:boolean):void;
  setStepLock(pattern:number,step:number,slot:number,parameter:number,value:number,enabled:boolean):void;
  setStepLane(pattern:number,step:number,lane:number,value:number):void;
  copyPattern(source:number,destination:number):void;
  clearPattern(pattern:number):void;
  captureChord():void;
  fill(enabled:boolean):void;
  getNoteNames():readonly string[];
  getMidiOutputs():readonly {id:string;name:string}[];
  selectMidiOutput(id:string):void;
  gridNote(pattern:number,step:number,note:number,on:boolean):void;
  lockSteps(pattern:number,steps:number[]):void;
  setRecording(enabled:boolean,quantize:number):void;
  beginEdit():void;endEdit():void;undo():void;redo():void;
  copySteps(pattern:number,start:number,count:number):void;
  pasteSteps(pattern:number,start:number):void;
  transformSteps(pattern:number,tool:number,start:number,count:number,amount:number):void;
  loadSongStudy():void;
  setSongEntry(at:number,pattern:number,repeats:number,transpose:number):void;
  removeSongEntry(at:number):void;
  setSongLoop(enabled:boolean):void;
  setSongMode(enabled:boolean):void;
  importMidi(bytes:Uint8Array,pattern:number):Promise<void>;
  exportFile(kind:'wav'|'midi',song:boolean,bars:number,progress?:(text:string)=>void):Promise<Blob>;
  generatePatterns(kind:0|1|2,parentA:number,parentB:number,amount:number,locks:number,kept:PatternChild[],progress:(text:string)=>void):Promise<SelectionResult>;
  applyPattern(child:PatternChild,pattern:number):Promise<void>;
  cancelEditorJob():void;
  startAudioRecording(progress:(frames:number,rate:number)=>void):Promise<void>;
  stopAudioRecording():Promise<Blob>;
}
export interface BenchmarkPatch {
  patch: number;
  name: string;
  wallSeconds: number[];
  medianWallAudioPercent: number;
  memoryBytes: number;
  peak: number;
}
export interface BenchmarkReport {
  engineSha256: string;
  appVersion: string;
  date: string;
  userAgent: string;
  sampleRate: number;
  oversampling: number;
  block: number;
  audioSeconds: number;
  warmupSeconds: number;
  trials: number;
  methodology: string;
  results: BenchmarkPatch[];
}
