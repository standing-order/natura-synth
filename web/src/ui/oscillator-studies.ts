export const oscillatorStudies = [
  {id:'organic',name:'Canopy · green pods'},
  {id:'rhizome',name:'Rhizome · bone & forest'},
  {id:'strata',name:'Strata · dark mineral'},
] as const;
export type OscillatorStudy = typeof oscillatorStudies[number]['id'];
export function oscillatorStudy(value:string|null):OscillatorStudy {
  return oscillatorStudies.find(study=>study.id===value)?.id??'organic';
}
