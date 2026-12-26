// Positions match the original ten keys in assets/spawns.txt. The camera
// stills bundled with the title screen were rendered by the WebGPU engine.
export const starts=[
  ['Qanat Quartier','Street 201',-386.56,-753.32,13.31],
  ['Abraj Quartier','Twin towers',-2316.39,-381.94,94.57],
  ['Porto Arabia','Marina district',-1010.15,-323.66,229.10],
  ['Medina Centrale','Town centre',108.12,130.61,207],
  ['Viva Bahriya','Beachfront',755.87,-103.55,76.89],
  ['Corso Venezia','Canal crossing',-658.12,-804.43,334.21],
  ['Marsa Malaz','Palace approach',-284.11,-631.53,77.48],
  ['Fasht Al Heraif','Ras Saihan bridge',1645.92,1004.67,137.87],
  ['Pearl Boulevard','Water garden',-545.84,-516.93,94.89],
  ['Al Safliya Street','Island approach',-2110,-310,106]
].map(([title,tag,x,z,yaw],i)=>({title,tag,x,z,yaw:yaw*Math.PI/180,i,key:String((i+1)%10)}));
export const tours=[
  ['T','Qanat canals','Street 201 to the canal crossing',0],
  ['I','Isola Dana','Ras Saihan bridge to the outer islets',7],
  ['J','St. Regis arrival','Across the water to the hotel entrance',10],
  ['V','Corso Venezia','Over the canal and past the gold disc',5],
  ['G','Porto gateway','From the gardens onto Pearl Boulevard',2],
  ['E','Viva Bahriya','Street 181 to the beach district',4],
  ['F','Floresta Gardens','Along the park to the fountain',8],
  ['K','Island entrance','Through the arch towards the twin towers',9]
].map(([key,title,tag,i])=>({key,title,tag,i}));
export const skies=[
  {value:0,name:'Morning',icon:'sun'},{value:1,name:'Dawn',icon:'dawn'},
  {value:3,name:'Afternoon',icon:'sun'},{value:2,name:'Sunset',icon:'evening'},
  {value:-1,name:'Night',icon:'night'}
];
export const cameras=['Cockpit','Chase','Bonnet','Drone'];
export const pad=n=>String(n).padStart(2,'0');
