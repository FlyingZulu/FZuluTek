# Compact vector study: EAST/WEST silhouettes manually simplified from the validated
# negative monochrome references. No original full-resolution asset is edited.
import math
WORD={
'EAST':'M8 3H28L26 10H15L13 16H23L21 23H11L9 29H20L18 36H0Z M23 36L40 3H49L53 36H44L43 28H34L30 36Z M37 21H43L42 12Z M79 3L77 10H64L62 16H73L77 22L72 36H53L56 29H65L67 23H58L54 17L59 3Z M82 3H104L102 11H95L88 36H79L86 11H80Z',
'WEST':'M1 3H9L7 22L19 3H26L24 22L36 3H44L28 36H19L20 21L11 36H2Z M48 3H68L66 10H55L53 16H63L61 23H51L49 29H60L58 36H39Z M87 3L85 10H74L72 16H82L85 22L80 36H61L64 29H73L75 23H66L62 17L67 3Z M90 3H110L108 11H102L95 36H86L93 11H88Z'
}
# All mini pictograms share 36x24 nominal space.
P={
'MIX':'M7 3V21M18 3V21M29 3V21 M3 9H11V13H3Z M14 14H22V18H14Z M25 6H33V10H25Z',
'VOL':'M6 20V16 M14 20V12 M22 20V7 M30 20V2',
'MUTE':'M9 12A9 9 0 1 0 27 12A9 9 0 1 0 9 12 M12 18L24 6',
'FILTER':'M3 5H33L23 14V21H13V14Z M10 10H26',
'CIG':'M3 8H33V16H3Z M24 8V16 M27 9L30 15',
'CUT':'M9 12A9 9 0 1 0 27 12A9 9 0 1 0 9 12 M18 12L24 5',
'LOOP':'M3 4H33V20H3Z M9 20L13 16H23L27 20 M14 10H22 M8 10A3.5 3.5 0 1 0 15 10A3.5 3.5 0 1 0 8 10 M21 10A3.5 3.5 0 1 0 28 10A3.5 3.5 0 1 0 21 10',
}
# Logo MODS: the O is an actual eight-tooth gear, S is connected to jack.
gear=' '.join( ('M' if i==0 else 'L')+f'{13.9+math.cos(i*math.pi/16)*(4.4 if i%4 in (0,3) else 6):.2f} {12+math.sin(i*math.pi/16)*(4.4 if i%4 in (0,3) else 6):.2f}' for i in range(32))+'Z M16.4 12A2.5 2.5 0 1 0 11.4 12A2.5 2.5 0 1 0 16.4 12Z'
def logo(u,n,x,y,w,h,c):
 if n in WORD:
  u.add(f'<path d="{WORD[n]}" transform="translate({x+2} {y+1}) scale({(w-4)/(105 if n=="EAST" else 110)} {(h-2)/39}) translate(0 0)" fill="{c}" fill-rule="evenodd"/>')
  return
 u.add(f'<g transform="translate({x} {y}) scale({w/36} {h/24})">')
 if n=='MODS':
  u.add('</g>')
  mods(u,x,y,w,h,c)
  return
 elif n=='LOOP':
  u.add('</g>')
  recycle(u,x,y,w,h,c)
  return
 elif n=='POW!':
  u.add(f'<path d="M3 19L6 5H10L13 8L10 13H5 M21 5Q15 4 14 13Q13 20 18 19Q23 19 24 11Q25 5 21 5 M26 5L25 19L31 10L32 19L36 5 M37 18L37 19" transform="translate(0 0) scale(.92 1)" fill="none" stroke="{c}" stroke-width="2.4" stroke-linecap="round" stroke-linejoin="round"/>')
 else:
  u.add(f'<path d="{P[n]}" fill="none" stroke="{c}" stroke-width="{3.5 if n=="VOL" else 2.15}" stroke-linecap="round" stroke-linejoin="round"/>')
 u.add('</g>')

# Final MODS composition validated in chat, 16 Dec. The S is lifted.
def mods(u,x,y,w,h,c):
 bg='#142d1b' if c=='#eee' else '#efefed'
 u.add(f'<g transform="translate({x} {y}) scale({w/145} {h/44}) translate(0 1)" fill="{c}">')
 u.add('<path d="M1 39L10 3H20L24 19L36 3H46L37 39H27L32 19L21 33L17 19L11 39Z"/>')
 gg=' '.join(('M' if k==0 else 'L')+f'{57+math.cos(k*math.pi/16)*(15 if k%4 in (0,3) else 19):.3f} {21+math.sin(k*math.pi/16)*(15 if k%4 in (0,3) else 19):.3f}' for k in range(32))+'Z M64.7 21A7.7 7.7 0 1 0 49.3 21A7.7 7.7 0 1 0 64.7 21Z'
 u.add(f'<path d="{gg}" fill-rule="evenodd" stroke="{bg}" stroke-width=".85"/>')
 u.add(f'<path d="M88 3H100L110 11L110 21L103 34L94 39H80Z M93 11L87 31H94L100 26L103 16L98 11Z" transform="translate(-8 0)" fill-rule="evenodd" stroke="{bg}" stroke-width=".65"/>')
 u.add('<g transform="translate(3 1.3) scale(.9 .88)">')
 cable="M136 8H124Q115 8 112 16Q108.5 24 118 24H130Q139 24 136 32Q133 39 124 39H117"
 u.add(f'<path d="{cable}" fill="none" stroke="{bg}" stroke-width="9"/><path d="{cable}" fill="none" stroke="{c}" stroke-width="7.5"/>')
 u.add('<rect x="133" y="2.4" width="10" height="11.2" rx="1.5"/><path d="M144 5H151L156 8L151 11H144Z"/>')
 u.add(f'<path d="M148 4.7V11.3 M151 5V11" stroke="{bg}" stroke-width="1.15"/><path d="M117 36.5L112 36.2L105 35 M117 39H106 M117 41.5L112 41.8L105 43" stroke="{c}" stroke-width="1.65" fill="none"/>')
 u.add('</g></g>')
# Standard black universal recycling character, DejaVu Sans U+267B outline.
# Source image from Commons selected by user not downloadable via available web tool;
# this is an explicitly marked compact substitute, not an identical source file.
RECYCLING_PATH='M810 1441H1200Q1258 1441 1291 1357L1365 1232L1464 1287H1470V1285Q1313 1010 1297 989H954V994Q1051 1047 1056 1056L858 1410Q823 1436 810 1436ZM708 1431Q813 1431 855 1339L904 1253L711 923Q444 1077 417 1096Q566 1356 588 1384Q637 1431 708 1431ZM1495 1005Q1661 727 1661 704L1663 665Q1663 563 1566 505Q1551 497 1511 497H1386Q1372 512 1197 826Q1221 849 1422 961ZM519 934Q690 646 692 633L580 696Q388 366 384 350L381 309L386 280H381L180 628L172 660Q176 691 256 819Q282 860 282 871L182 928V931H410ZM1138 584H1140V469H1534Q1567 469 1597 495H1600Q1600 486 1399 138Q1375 115 1344 115H1140V0H1135L967 293ZM873 469 878 463V120L873 115H583Q467 115 420 243L415 291Q415 339 499 469Z'

def recycle(u,x,y,w,h,c):
 sc=min(w/1491,h/1441)
 u.add(f'<path d="{RECYCLING_PATH}" transform="translate({x+(w-1491*sc)/2} {y+(h+1441*sc)/2}) scale({sc} {-sc}) translate(-172 0)" fill="{c}"/>')
