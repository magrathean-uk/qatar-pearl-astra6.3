// One filtered byte per two-metre cell. Built from the same OSM geometry
// as the driving surface and the full-screen map. No runtime tile service.
import sharp from 'sharp';

export async function navigation({shapes}) {
  const path = key => shapes[key].map(a=>'M'+a.join(' ')).join('');
  const fill = (key,c) => `<path fill="#${c.repeat(3)}" fill-rule="evenodd" d="${path(key)}"/>`;
  const line = (key,c,w) => `<path fill="none" stroke="#${c.repeat(3)}" stroke-width="${w}" d="${path(key)}"/>`;
  const svg = `<svg xmlns="http://www.w3.org/2000/svg" width="4096" height="3072"
    viewBox="-4512 -3456 8192 6144" stroke-linecap="round" stroke-linejoin="round">
    <rect x="-4512" y="-3456" width="8192" height="6144" fill="#000"/>
    ${fill('land','52')}${fill('water','00')}${fill('beach','72')}
    ${fill('building','32')}${line('service','91',4.5)}
    ${line('road','21',12)}${line('road','fb',8.5)}
  </svg>`;
  const data=await sharp(Buffer.from(svg)).extractChannel(0).raw().toBuffer();
  if(data.length!==4096*3072) throw Error('Navigation texture has the wrong extent');
  return data;
}
