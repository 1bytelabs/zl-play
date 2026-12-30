export const PAD_NOTES=['C','C#','D','D#','E','F','F#','G','G#','A','A#','B'];
export function padNote(text){const m=String(text||'').trim().match(/^(?:pad\s*:\s*)?([A-G])([#b]?)$/i);if(!m)return null;const base={C:0,D:2,E:4,F:5,G:7,A:9,B:11}[m[1].toUpperCase()];return PAD_NOTES[(base+(m[2]==='#'?1:m[2]==='b'?-1:0)+12)%12];}
export function noteAt(markers,position,initial,transpose=0){let result=padNote(initial);for(const marker of [...markers].sort((a,b)=>a.time-b.time)){if(marker.time>position+.0001)break;result=padNote(marker.note)||result;}const index=PAD_NOTES.indexOf(result);return index<0?null:PAD_NOTES[(index+transpose+120)%12];}
export const REGION_COLOURS = Object.freeze({
  "Contagem": "#90959F",
  "Intro": "#C8A832",
  "Instrumental": "#299EB7",
  "Interlúdio": "#91A94E",
  "Turnaround": "#B9739C",
  "Verso": "#477FB8",
  "Verso 1": "#477FB8",
  "Verso 2": "#4274A9",
  "Verso 3": "#568AB8",
  "Verso 4": "#396A9A",
  "Verso 5": "#608BB0",
  "Pre-Refrão": "#9864CB",
  "Pre-Refrão 1": "#9864CB",
  "Pre-Refrão 2": "#8658B9",
  "Rampa": "#D16D40",
  "Refrão": "#3D9756",
  "Refrão 1": "#3D9756",
  "Refrão 2": "#37874D",
  "Refrão 3": "#539C63",
  "Refrão 4": "#307645",
  "Refrão 5": "#619F6E",
  "Coro": "#CC5A89",
  "Ponte": "#B1854C",
  "Ponte 1": "#B1854C",
  "Ponte 2": "#A27943",
  "Ponte 3": "#B68F60",
  "Ponte 4": "#916B3B",
  "Ponte 5": "#B69A75",
  "Riff": "#6779AD",
  "Solo": "#D89432",
  "Grande Pausa": "#6E7785",
  "Repete": "#8A9B79",
  "Tag": "#AB9470",
  "Final": "#BA4855",
  "Saida": "#88636F",
  "Outro": "#AF8B7B"
});
const colourKey = name => String(name || "").normalize("NFD").replace(/[\u0300-\u036f]/g, "").replace(/[-_]/g, " ").replace(/\s+/g, " ").trim().toLowerCase();
const normalizedRegionColours = new Map(Object.entries(REGION_COLOURS).map(([name, colour]) => [colourKey(name), colour]));
export function regionColor(name) {
  const key = colourKey(name);
  return normalizedRegionColours.get(key) || normalizedRegionColours.get(key.replace(/ \d+$/, "")) || "#7568AD";
}

export function gainSuggestion(reference,loudness,peak,ceiling=-1){if(![reference,loudness,peak].every(Number.isFinite))throw Error('Sinal silencioso ou medição inválida.');const desired=reference-loudness,headroom=ceiling-peak,gain=Math.max(-60,Math.min(24,desired,headroom));return {desired,gain,limited:gain<desired-.05,remaining:desired-gain};}
