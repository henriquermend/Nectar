const base = {
  width: 24, height: 24, viewBox: '0 0 24 24', fill: 'none', stroke: 'currentColor',
  strokeWidth: 1.5, strokeLinecap: 'round' as const, strokeLinejoin: 'round' as const,
};

export const IconPedal = ({ arrow }: { arrow: 'in' | 'out' }) => (
  <svg {...base}>
    <rect x="7" y="3.5" width="10" height="17" rx="2" />
    <circle cx="12" cy="8" r="1.6" />
    <circle cx="12" cy="16" r="1.8" />
    {arrow === 'in' ? <path d="M2 12h3.5M4 10.3 5.7 12 4 13.7" /> : <path d="M18.5 12H22M20.3 10.3 22 12l-1.7 1.7" />}
  </svg>
);
export const IconAmp = () => (
  <svg {...base}>
    <rect x="2.5" y="6.5" width="19" height="11" rx="1.5" />
    <path d="M2.5 12.5h19" />
    <circle cx="7" cy="15" r=".7" /><circle cx="10.5" cy="15" r=".7" /><circle cx="14" cy="15" r=".7" /><circle cx="17.5" cy="15" r=".7" />
  </svg>
);
export const IconCab = () => (
  <svg {...base}>
    <rect x="5" y="3" width="14" height="18" rx="1.5" />
    <circle cx="12" cy="12.5" r="5" />
    <circle cx="12" cy="12.5" r="1.2" />
  </svg>
);
export const IconEq = () => (
  <svg {...base}>
    <path d="M6 4v16M12 4v16M18 4v16" />
    <rect x="4" y="8" width="4" height="3" rx="1" fill="currentColor" />
    <rect x="10" y="13" width="4" height="3" rx="1" fill="currentColor" />
    <rect x="16" y="6.5" width="4" height="3" rx="1" fill="currentColor" />
  </svg>
);
export const IconDrop = () => (
  <svg {...base} width={28} height={28}>
    <path d="M12 3.5c3 4 5.5 7 5.5 10a5.5 5.5 0 0 1-11 0c0-3 2.5-6 5.5-10z" />
    <path d="M9.5 14a2.5 2.5 0 0 0 2 2.2" />
  </svg>
);
export const IconBolt = () => (
  <svg {...base} width={28} height={28}>
    <path d="M13 3 5.5 13.5H11L10 21l8-11h-5.5z" />
  </svg>
);
export const IconMoon = () => (
  <svg {...base} width={28} height={28}>
    <path d="M19 14.5A7.5 7.5 0 0 1 9.5 5a7.5 7.5 0 1 0 9.5 9.5z" />
    <path d="M17 4v3M15.5 5.5h3" />
  </svg>
);
export const IconPlay = () => (
  <svg viewBox="0 0 24 24" width={12} height={12} fill="currentColor"><path d="M7 4.5v15l12-7.5z" /></svg>
);
export const IconStop = () => (
  <svg viewBox="0 0 24 24" width={12} height={12} fill="currentColor"><rect x="6" y="6" width="12" height="12" rx="1.5" /></svg>
);
export const IconChevron = () => (
  <svg viewBox="0 0 24 24" width={14} height={14} fill="none" stroke="currentColor" strokeWidth={2} strokeLinecap="round" strokeLinejoin="round"><path d="m6 9 6 6 6-6" /></svg>
);
export const IconArrow = ({ dir }: { dir: 'left' | 'right' }) => (
  <svg viewBox="0 0 24 24" width={16} height={16} fill="none" stroke="currentColor" strokeWidth={2} strokeLinecap="round" strokeLinejoin="round">
    <path d={dir === 'left' ? 'M15 5l-7 7 7 7' : 'M9 5l7 7-7 7'} />
  </svg>
);
export const IconLogo = () => (
  <svg viewBox="0 0 24 24" width={16} height={16} fill="none" stroke="currentColor" strokeWidth={1.5} strokeLinejoin="round">
    <path d="M12 2.5 20 7v10l-8 4.5L4 17V7z" />
    <circle cx="12" cy="12" r="2.6" />
  </svg>
);
