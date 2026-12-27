const S = (d, v = '0 0 48 48') => `<svg viewBox="${v}" fill="none" stroke="#d9c9a6" stroke-width="1.6" stroke-linejoin="round" stroke-linecap="round">${d}</svg>`;
const cup = (c, g) => S(`<defs><linearGradient id="c${g}" x1="0" y1="0" x2="0" y2="1"><stop stop-color="${c[0]}"/><stop offset="1" stop-color="${c[1]}"/></linearGradient></defs><path d="M11 9h26c0 13-4 20-13 21C15 29 11 22 11 9Z" fill="#2a211a"/><path d="M13 14h22c-.8 8.600-4 13.400-11 14.200C17 27.400 13.800 22.600 13 14Z" fill="url(#c${g})" stroke="none"/><path d="M24 30v8M16 41h16M18 41c1-3 3-3.600 6-3.600S29 38 30 41M9.500 9h29"/><path d="M11 13c-5 0-6 8 2.500 9.500M37 13c5 0 6 8-2.500 9.500"/>`);
export const ICON = {
  flask: cup(['#ffb257', '#a83a10'], 'a'), flaskfp: cup(['#9cc4ef', '#2f5a8c'], 'b'),
  soul: `<svg viewBox="0 0 32 40"><defs><radialGradient id="so" cy=".72"><stop stop-color="#fff0c8"/><stop offset=".4" stop-color="#f59a3f"/><stop offset="1" stop-color="#8a2a0a" stop-opacity=".25"/></radialGradient></defs><path d="M16 1c2 9 12 13 12 25 0 8-5.500 13-12 13S4 34 4 26C4 18 11 15 11 9c3 1.500 4 4 4 7 2-4 2-9 1-15Z" fill="url(#so)"/></svg>`,
  flame: S('<path d="M24 6c2 9 12 13 12 23 0 8-5.500 13-12 13s-12-5-12-13c0-7 6-10 6-16 4 2 5 5 5 8 2-4 2-9 1-15Z" fill="#7a2c0c"/><path d="M24 25c1 4 5 5 5 10 0 4-2.500 6-5 6s-5-2-5-6c0-3 3-4 5-10Z" fill="#f2a049" stroke="none"/>'),
  nova: S('<circle cx="24" cy="24" r="6.500" fill="#f2c069"/><path d="M24 4v9M24 35v9M4 24h9M35 24h9M9.800 9.800l6.400 6.400M31.800 31.800l6.400 6.400M38.200 9.800l-6.400 6.400M16.200 31.800l-6.400 6.400"/><circle cx="24" cy="24" r="15" stroke-dasharray="3 4"/>'),
  bless: S('<path d="M22 4h4l2 26h-8L22 4Z" fill="#5b2a12"/><path d="M14 30h20M24 30v11M20 43h8"/><path d="M12 24c-4-4 0-8-1-13 4 3 6 6 5 10M36 24c4-4 0-8 1-13-4 3-6 6-5 10" stroke="#f08a3c"/>'),
  stone: S('<path d="M10 30 16 14l14-5 9 12-4 16-15 4L10 30Z" fill="#25211f"/><path d="m16 14 8 11 15-4M24 25l-4 16M24 25 10 30" stroke="#8d7f68"/><path d="m27 13 3 5" stroke="#f08a3c"/>'),
  ember: S('<path d="M24 8 36 20 30 38 18 38 12 20 24 8Z" fill="#6d1f08"/><path d="m24 8 1 14 11-2M25 22l5 16M25 22l-7 16M25 22 12 20" stroke="#ffb45e"/>'),
  letter: S('<path d="M7 13h34v23H7z" fill="#3a2f23"/><path d="m7 13 17 13 17-13"/><circle cx="24" cy="27" r="4" fill="#8b1f14" stroke="none"/>'),
  tal: S('<path d="M24 5v9" /><circle cx="24" cy="27" r="13" fill="#2a211a"/><path d="M24 18v18M17 25h14" stroke="#f0b36a"/>'),
  none: S('<path d="M14 14 34 34M34 14 14 34" opacity=".4"/>'),
  arrow: `<svg viewBox="0 0 24 24" width="100%"><path d="M12 1 20 22 12 17 4 22Z" fill="#7a1410" stroke="#f4e3c0" stroke-width="1.500"/></svg>`,
};
