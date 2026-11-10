export const oscillatorStudies = [
  {id:'organic',name:'Canopy · green pods'},
  {id:'rhizome',name:'Rhizome · bone & forest'},
  {id:'strata',name:'Strata · dark mineral'},
] as const;
export type OscillatorStudy = typeof oscillatorStudies[number]['id'];
export const oscillatorAppearances = [{id:'dark',name:'Dark'},{id:'light',name:'Light'}] as const;
export type OscillatorAppearance = typeof oscillatorAppearances[number]['id'];
export function parseOscillatorAppearance(value:string|null):OscillatorAppearance {
  return oscillatorAppearances.find(appearance=>appearance.id===value)?.id??'dark';
}
export function oscillatorStudy(value:string|null):OscillatorStudy {
  return oscillatorStudies.find(study=>study.id===value)?.id??'strata';
}
