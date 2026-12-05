# A look of its own: visual identity for the tutor

2026-12-05. Research notes, nothing built. The question: what would make the tutor look like itself rather
than a descendant of 3Blue1Brown, and which small set of whole looks (app and stage together, no colour pickers)
it could ship.

Marks on every fact: **(opened)** the page itself was read; **(summary)** only a search engine's summary was
seen; **(memory)** my own recollection, unchecked. Hex values I chose or estimated are marked **(mine)**.
Every contrast ratio and colour distance in these notes was computed by a script (below), not estimated.

How the numbers were made (a scratch script, not in the repo; easy to redo):
- **WCAG 2 contrast** from relative luminance, (L1 + 0.05) / (L2 + 0.05).
- **APCA Lc** with the 0.0.98G constants as I remember them (memory): exponents 0.56/0.57 (dark on light)
  and 0.65/0.62 (light on dark), scale 1.14, offset 0.027, black clamp 0.022^1.414. Negative Lc = light text on
  a dark ground. Treat as indicative.
- **Colour-vision deficiency**: Machado, Oliveira and Fernandes (2009) matrices at severity 1.0 (full
  dichromacy: protan, deutan, tritan), applied in linear RGB (memory for the matrices). This is the worst case;
  most colour-deficient viewers are anomalous trichromats and see more than this.
- **Distance** between two colours: CIEDE2000 (ΔE00). The figure reported for a palette is the *worst pair*.
  Rules of thumb I use (mine, not from a source): ΔE00 above about 20 reads as plainly different hues at a
  glance; 10 to 20 is distinguishable side by side; below about 6 two lines will be confused. Paul Tol's
  "bright" set, which he calls colour-blind safe, scores 8.6 worst-case by this measure, so 8 to 10 is the
  realistic bar for 7 or 8 colours, not 20.
- **OKLCH** to move lightness and chroma while holding a hue (Björn Ottosson's OKLab matrices, memory).

## 0. Where the tutor stands today

Read from the repo (opened):
- Stage ground `#161B26`, ink `#E8ECF3`, muted `#808A9C`, grid `#303848` (`rm/raymanim.cpp`).
- Categorical, in order: blue `#58A6FF`, orange `#F08A4C`, green `#6ACC82`, purple `#B088F5`, yellow `#F0CC5C`,
  then teal `#48CCCC`, pink `#EE80C0`, brown `#C49668`, lime `#BEE05A`, red `#EE6262`.
- The interface's own colours are separate (`chat/theme.mjs`): ground `#12141A`, accent `#6F9BFF`. So the app
  and the stage are two different darks (the frame shows), and the app's accent is a blue close to the stage's
  first category.
- Labels: a sans (Plex if present, else Arial Unicode); formulas MathJax 3.2.2, SVG output, TeX fonts
  (`tools/tex/`); manim's `smooth` easing.
- `docs/images/stage.png`: slate ground, rounded outlined boxes in category colours, thin grey grid, small grey
  axis numbers, white formulas, centred subtitles with spoken keywords tinted.

Measured on today's ground (script): ink 14.5:1; hues 6.3 to 11.1:1 (all pass 4.5). Worst pairs: normal vision
ΔE00 18.3 (purple/pink); **deutan 1.6 (blue `#58A6FF` / purple `#B088F5`)**, protan 4.6 (same pair), tritan 5.1
(green/teal). So for a red-green colour-blind learner (about 1 in 12 men, memory), category 1 and category 4 are
the same colour today. Any new look should fix this whatever else it does.

My judgement of why it reads as borrowed: the near-black slate ground, the saturated-pastel hues at one
lightness, and white Computer Modern formulas are exactly manim's three defaults.

## 1. What makes a look recognisable: a survey

Each: ground / ink / accent / palette / type / line / motion / **the one thing**.

**1. 3Blue1Brown (manim).** The ManimGL default config (opened,
https://raw.githubusercontent.com/3b1b/manim/master/manimlib/default_config.yml): camera background `#333333`;
`blue_c #58C4DD`, `teal_c #5CD0B3`, `green_c #83C167`, `yellow_c #FFFF00`, `gold_c #F0AC5F`, `red_c #FC6255`,
`maroon_c #C55F73`, `purple_c #9A72AC`, `grey_c #888888`, `pink #D147BD`, `orange #FF862F`, white `#FFFFFF`,
`blue_e #1C758A`; default stroke width 4.0; text font Consolas; TeX through LaTeX, so Computer Modern. The
constants file maps `BLUE = BLUE_C` etc. (opened, constants.py). The videos themselves look near-black, darker
than `#333` (memory). Motion: `smooth` easing, strokes drawn then filled ("Write", "ShowCreation"),
`TransformMatchingTex` moving glyphs between equations (memory). Measured on `#333333`: hues 3.2 to 11.8:1;
worst pairs normal 17.3, deutan 4.8, **protan 1.3 (green/gold)**, tritan 3.2. **The one thing:** five pastel
"C" shades on near-black, and Computer Modern for everything. The Pi creatures are the mascot.

**2. Kurzgesagt.** Flat vector illustration with saturated colour and round shapes (summary,
https://artsatmichigan.umich.edu/ink/2019/09/27/simple-bright-beautiful-the-work-of-kurzgesagt ; the studio's
own description: vector, pixel and infographics, summary, https://kurzgesagt.org/youtube/). No published palette.
From memory: deep navy and violet grounds, neon pinks, warm yellows, soft glows and gradients, a rounded
geometric sans, the duck-billed birds. Motion: constant gentle life, everything bobs and the camera drifts and
dollies through layered parallax (memory). **The one thing:** a lit night sky of rounded shapes; every frame is
an illustration, not a diagram.

**3. Primer (Justin Helps).** No source found (the search returned nothing on it). From memory: rendered in
Blender, soft studio lighting, round "blob" creatures, a light warm-grey or pastel ground, simulations shown as
populations of blobs and bar charts that grow. **The one thing:** the characters are the data.

**4. Brilliant.** A brand refresh in 2023 (summary, a Wikipedia mirror). Generated design-token sites claim a
coral `#FC6E51` and an in-house sans (summary, https://www.webdesignhot.com/design.md/brilliant-org/ ;
unverified, treat as weak). From memory: white ground, bold flat illustrations with thick dark outlines,
puzzle-like interactive widgets, green for correct. **The one thing:** the interactive puzzle card.

**5. Desmos.** Default colours (opened, https://www.desmos.com/api/v1.13/docs/index.html): RED `#c74440`, BLUE
`#2d70b3`, GREEN `#348543`, PURPLE `#6042a6`, ORANGE `#fa7e19`, BLACK `#000000`, cycled; UI accent `#2f72dc`
(summary). White ground, light grey grid with darker major lines, thick curves (memory). Measured on white: four
of five pass 4.5:1 (orange 2.6); worst pairs normal 21.2, deutan 5.9 (red/green), protan 11.4, tritan 9.0.
**The one thing:** thick, fully saturated curves on graph paper; sliders everywhere.

**6. Distill.pub.** Template CSS (opened,
https://raw.githubusercontent.com/distillpub/template/master/src/styles/styles-base.css): a system sans stack
with Fira Sans in it, 14 px rising to 16 px, captions at 60% black, links `#004276`. White ground, hairlines,
generous margins, figures inside the text column and margin notes (memory); math by KaTeX (memory). **The one
thing:** the figure as a paragraph: quiet, white, every colour explained in the sentence next to it.

**7. Observable.** `schemeObservable10` (opened, d3-scale-chromatic source):
`#4269d0 #efb118 #ff725c #6cc5b0 #3ca951 #ff8ab7 #a463f2 #97bbf5 #9c6b4e #9498a0`; it replaced Tableau 10 as
Plot's default, "a slightly more saturated vibe", by Jeff Pettiross (summary,
https://observablehq.com/blog/crafting-data-colors ; the page itself refused us). Measured, first 8 on white:
only the first passes 4.5:1, worst deutan pair 2.6 (teal/pink). **The one thing:** a data notebook; the palette
is the brand.

**8. Bartosz Ciechanowski's articles** (https://ciechanow.ski). Opened one article's text (opened,
https://ciechanow.ski/curves-and-surfaces/): figures are interactive, with sliders and drag. The styling was not
readable from the fetch. From memory: a white page, a plain sans, every figure a softly lit, solid-coloured 3D
model you can turn, pastel colours on white, no decoration. **The one thing:** you hold every figure in your
hand; the prose stops and lets you play.

**9. Oliver Byrne's Euclid (1847).** Red, yellow and blue (and black) on cream paper; the proofs name angles and
lines by small coloured shapes instead of letters (memory; the Rougeux reconstruction at
https://www.c82.net/euclid/ refused the fetch with 403). Caslon-style type, wood-engraved figures (memory).
**The one thing:** a thing *is* its colour: the text points at the picture with the picture's own colour. This
is the tutor's axiom 3 printed in 1847, which makes it the most fitting ancestor on the list.

**10. Swiss print and the Vignelli subway map (1972).** Unimark's map (Vignelli, Charysyn, Noorda) kept colours
assigned before it; the trunk-line colour system of 1979 (Tauranac) is still used (summary,
https://www.nytransitmuseum.org/?p=27393 , https://www.moma.org/collection/works/89300 ). The MTA publishes its
official hex values in a dataset (summary, https://catalog.data.gov/dataset/mta-colors ; the files were not
opened). From memory: red `#EE352E`, green `#00933C`, purple `#B933AD`, blue `#0039A6`, orange `#FF6319`,
yellow `#FCCC0A`, brown `#996633`, lime `#6CBE45`, grey `#A7A9AC`; Helvetica on the signs; lines only at 0°,
45° and 90°, stations as dots or ticks, a beige-white ground. Mini Metro is the game descended from it (summary,
https://killscreen.com/learn-science-subway-mini-metro ). Measured on `#F5F5F2` (my ground): yellow 1.4:1,
orange 2.7:1; deutan worst 3.0 (green/brown). **The one thing:** a strict geometry (angles, one line weight)
makes any network look calm.

**11. Tufte's books.** Tufte CSS (opened,
https://raw.githubusercontent.com/edwardtufte/tufte-css/gh-pages/tufte.css): ground `#fffff8`, text `#111`, ET
Book (a Bembo revival), root 15 px; a dark mode at `#151515` / `#ddd`. From memory: sidenotes, sparklines,
small multiples, a muted red as the only accent, the "data-ink" rule. **The one thing:** nothing on the page
that is not data or its label: the tutor's "zero" axiom again.

**12. Blueprints and cyanotypes.** Prussian blue ground (the iron cyanide of the cyanotype), white lines, a fine
grid, dimension lines with arrowheads, single-stroke technical lettering, two line weights (memory; ISO 128 line
widths such as 0.25 and 0.5 mm, memory). **The one thing:** everything is a measured line; colour is almost
absent, so meaning sits in line weight and annotation.

**13. Chalkboards.** Green-black or black slate, chalk white, chalk yellow and pink, dusty strokes; motion is the
hand writing in real time (memory). **The one thing:** you see it being written, which the tutor already does.
Taken literally it is a cliché of educational software (my judgement).

**14. Saul Bass's film titles.** Cut-paper flat shapes, two or three colours (red, black, off-white or orange),
rough hand-cut type; shapes slide, split and assemble to the music (Vertigo, Anatomy of a Murder, North by
Northwest's grid of lines) (memory). **The one thing:** motion as composition: a few flat shapes do everything.

**15. Teenage Engineering instruments.** OP-1: four encoders whose colours match the parameter they drive on
the screen; avionics-grade encoders; light grey aluminium body; praised for its "clever colour scheme" (summary,
https://www.musicradar.com/reviews/teenage-engineering-op-1 ,
https://en.wikipedia.org/wiki/Teenage_Engineering_OP-1 ). From memory: the encoders are blue, green, white and
orange; the screen draws playful geometric graphics on black; a signature orange. **The one thing:** colour is a
mapping between a control and what it changes, never decoration.

**16. NASA Graphics Standards Manual (Danne & Blackburn, 1975).** NASA Red, Pantone 179, given as `#E03C31`;
Helvetica beside the "worm" logotype; a strict grid; official 1976 to 1992 (summary,
https://www.printmag.com/branding/the-inside-story-of-nasas-worm-logo/ ,
https://www.nasa.gov/nasa-brand-center/brand-guidelines ; dates differ between sources). **The one thing:** one
red, one typeface, one grid, applied everywhere without exception.

**17. Phosphor terminals.** P1 green, peak 525 nm; P3 "amber", peak 602 nm, some datasheets call it yellow
(summary, https://en.wikipedia.org/wiki/Monochrome_monitor ). Glow and persistence trails (memory). **The one
thing:** one colour; meaning by brightness. Not a candidate here: a single hue cannot carry 7 categories. Its
persistence trail is worth stealing for the pointer.

**18. Games with diagram interfaces** (memory unless marked). Mini Metro (above). Return of the Obra Dinn:
two-colour dithered 1-bit, an old Mac monitor. Zachtronics' Opus Magnum: parchment, brass and engraved
alchemical diagrams. FTL: a schematic ship cross-section, colour only for state. **The one thing**, shared:
one rendering constraint held throughout.

### What the survey says about recognisability (my synthesis)

1. **A rule, held everywhere, beats a palette.** Byrne (colour = the thing), Vignelli (three angles, one weight),
   Tufte (data ink only), Teenage Engineering (colour = control), NASA (one red, one grid). The looks that are
   recognised in one frame each have a constraint visible in every frame.
2. **The ground carries most of the identity.** Cream paper, Prussian blue, slate, white graph paper, black
   phosphor: the ground is what people remember first. Today's slate is manim's.
3. **One typeface and one accent**, used with discipline.
4. **A motion habit**: manim writes then fills; Kurzgesagt drifts; Bass assembles; a chalkboard is written.
5. Palettes alone are not identities: Observable 10 and Tableau 10 are recognisable only to chart people.

## 2. Dark or light: the evidence

**Reading favours positive polarity (dark on light), most for small text.**
- Piepenbrock, Mayr, Mund and Buchner (2013, Ergonomics 56): acuity and proofreading better with dark text on
  light for young and older adults; they recommend positive polarity for all ages (summary,
  https://documentacion.fundacionmapfre.org/documentacion/publico/pt/bib/143702.do?format=xml ).
- Piepenbrock, Mayr and Buchner (2014, Ergonomics): pupils smaller and proofreading better with positive
  polarity; the small-pupil (sharper retinal image) explanation "cannot be rejected" (summary,
  https://informahealthcare.com/doi/abs/10.1080/00140139.2014.948496 ). Also 2014a: the advantage is largest for
  small letters (as cited in Mathôt and Ivanov 2019, opened).
- Mathôt and Ivanov (2019, PeerJ): small pupils help fine discrimination only near the acuity limit; large
  pupils help detect faint things in the periphery; they argue positive polarity mainly helps detailed text, and
  detection tasks may do better on dark (opened, https://pmc.ncbi.nlm.nih.gov/articles/PMC6925951 ).
- Dobres, Chahine and Reimer (2017, Applied Ergonomics): glance legibility worst for light-on-dark in a dark
  room; positive polarity better; everything better in bright light (summary,
  https://pubmed.ncbi.nlm.nih.gov/28166901/ ).

**Fatigue over long sittings: mixed and small.** A 2021 IEEE Access study found dark mode lowered measured
fatigue (blink rate, accommodation) while people *rated* light mode less tiring and preferred it; a 2025 tablet
crossover (30 people) found no significant difference; a 2024 Sensors study found ambient light mattered and
yellow text was best among light-on-dark colours (all summary, https://pmc.ncbi.nlm.nih.gov/articles/PMC11175232/
and search results listed there). No large study settles it.

**Halation and astigmatism.** Light text on dark is said to bleed for people with astigmatism; the "about half"
figure traces to a 2014 press piece and was not confirmed (summary). Mechanism is plausible (a dilated pupil
lets in more aberrated light, memory). Practical rule from several sources: avoid pure white on pure black;
off-white on charcoal (summary).

**What it means here (my reading):**
- The tutor's labels are small (14 px) and its formulas fine: the polarity evidence favours a light ground for
  exactly this content. The effect is modest, not decisive.
- The stage is also a picture watched for detection (a dot arrives, a line grows): dark helps that slightly, and
  dark is what learners at night and in dim rooms will want.
- So: ship a light and a dark of the same identity, follow the Mac's appearance (no picker), and keep ink off
  pure white on dark (13 to 15:1 is enough; 21:1 adds halation).

**Colour in instruction.**
- Signalling helps: Richter, Scheiter and Eitel (2016), 27 studies, N = 2,464, r = .17 for comprehension and
  transfer, strongest for learners with low prior knowledge (summary,
  https://b2find.eudat.eu/dataset/edf0e3e7-9eee-56de-9e2f-904511bfe462 ). Alpizar, Adesope and Wong (2020): d =
  .38 (summary). Schneider et al. (2018): g = .53 retention, .33 transfer (summary of a summary; unverified).
- Colour coding text to picture specifically: Ozcelik et al. (2009), 52 people, eye tracking: colour coding
  improved retention and transfer, because matching text to picture was faster (summary,
  https://ada.atilim.edu.tr/entities/publication/0ce25437-c4c2-44cf-ac64-4556480bafa4 ). This is the tutor's
  tinted spoken keyword and Byrne's method.
- Emotional design: warm colours and round shapes raised positive affect and comprehension (Plass et al. 2014);
  meta-analysis (Brom, Starkova and D'Mello 2018): retention d = .39, comprehension d = .32, affect results
  inconclusive (summary, https://pmc.ncbi.nlm.nih.gov/articles/PMC6987435 ).
- **When colour hurts** (memory, consistent with the signalling literature): colour that carries no meaning is a
  seductive detail and competes for attention; inconsistent coding (the same hue meaning two things) costs more
  than no coding; too many hues at once stop being searchable (preattentive pop-out is lost past about 5 to 7
  categories, memory); and colour-only coding fails for the colour-deficient. The tutor's axiom 3 already
  forbids the first two; the third argues for a palette whose *first* four or five hues are the most distinct,
  because most scenes use only those.

## 3. Categorical palettes

All measured by the script on white and on today's dark ground. "Worst" = smallest ΔE00 of any pair.

| set | hex | on white: WCAG range | on dark `#161B26` | worst ΔE00 normal / deutan / protan / tritan |
|---|---|---|---|---|
| Okabe-Ito (7, no black) | `#E69F00 #56B4E9 #009E73 #F0E442 #0072B2 #D55E00 #CC79A7` | 1.3 (yellow) to 5.2 | 3.3 (blue) to 13.0 | 21.7 / 11.6 / 12.2 / 10.9 |
| Tol bright | `#4477AA #EE6677 #228833 #CCBB44 #66CCEE #AA3377 #BBBBBB` | 1.8 to 6.1 | 2.8 to 9.4 | 20.7 / 14.8 / 14.2 / 8.6 |
| Tol vibrant | `#EE7733 #0077BB #33BBEE #EE3377 #CC3311 #009988 #BBBBBB` | n/a | 3.3 to 9.0 | 18.3 / 14.4 / 13.7 / 8.6 |
| Tol muted (9) | `#CC6677 #332288 #DDCC77 #117733 #88CCEE #882255 #44AA99 #999933 #AA4499` | 1.6 to 12.2 | n/a | 15.0 / 14.3 / 11.8 / 11.5 |
| Tableau 10 (first 8) | `#4e79a7 #f28e2c #e15759 #76b7b2 #59a14f #edc949 #af7aa1 #ff9da7` | 1.6 to 4.6 | n/a | 18.1 / **0.7** / 4.1 / 8.0 |
| Observable 10 (first 8) | as above | 1.9 to 5.0 | n/a | 18.4 / 2.6 / 6.0 / 8.2 |
| ColorBrewer Dark2 | `#1b9e77 #d95f02 #7570b3 #e7298a #66a61e #e6ab02 #a6761d` | 2.1 to 4.4 | n/a | 17.4 / 3.3 / 2.1 / 5.8 |
| tutor today (first 7) | see §0 | n/a | 6.3 to 11.1 | 18.3 / **1.6** / 4.6 / 5.1 |

Sources: Okabe-Ito, from Okabe and Ito's Color Universal Design, popularised by Wong (2011, Nature Methods 8:441),
who notes blue is hard to see on black (summary, https://www.nature.com/articles/nmeth.1737 ; hex values from
secondary sites, summary). Tol's schemes (opened, https://sronpersonalpages.nl/~pault/): bright, vibrant, muted
and medium-contrast are stated colour-blind safe; light is "reasonably distinct"; none is said to be for dark
grounds; the greys are part of bright and vibrant, the pale grey in muted is for bad data. Tableau 10, d3's
Set2/Dark2 and Observable 10: opened in the d3-scale-chromatic source
(https://github.com/d3/d3-scale-chromatic/tree/main/src/categorical). IBM Carbon (opened,
https://carbondesignsystem.com/data-visualization/color-palettes/): 14 colours to be used strictly in order,
the order chosen so neighbours contrast; light theme `#6929c4 #1192e8 #005d5d #9f1853 #fa4d56 #570408 #198038
#002d9c #ee538b #b28600 #009d9a #012749 #8a3800 #a56eff`; the dark-theme values were not in the fetched text
(from memory: `#8a3ffc #33b1ff #007d79 #ff7eb6 #fa4d56 #fff1f1 #6fdc8c #4589ff #d12771 #d2a106 #08bdba #bae6ff
#ba4e00 #d4bbff`, unchecked). Carbon's team found their dark palette worked better than their light one, and
keeping 3:1 against the ground was the hard part (summary, Carbon's Medium post).

**What the measurements say:**
- **On a light ground, no published palette keeps all 7 hues at 3:1 and colour-blind safe.** Yellow and sky blue
  are always the casualties (Okabe-Ito yellow 1.3:1). Light themes must swap yellow for ochre and darken the sky
  blue, or draw light hues only as fills with an ink outline.
- **On a dark ground the problem flips**: dark blue and dark purple fail (Okabe-Ito blue 3.3:1, Tol's purple
  2.8:1), light hues are easy. Dark grounds give more room: the best dark sets reach a worst dichromat pair of
  about 12, the best light sets about 10 to 11.
- Popular chart palettes (Tableau 10, Observable 10, Dark2) collapse a pair for deutans. Okabe-Ito and Tol are
  the only ones above 8 in every simulation.
- **Lightness is the axis that survives colour-blindness.** For a dichromat, red-green differences vanish and
  what is left is light-dark and blue-yellow. A safe set spreads its hues across lightness, not only around the
  hue circle. Today's palette (all at one lightness) is the textbook failure.

**Pairing a dark and a light theme so a category keeps its hue.** Hold the OKLCH hue angle, set lightness per
ground, and let chroma fall where the gamut ends. Tried here: simply mirroring lightness (L' = k − L) kept hue
within a few degrees but the worst dichromat pair fell from about 12 to 4.5 (the light Instrument set mirrored
onto a light ground). Each mode needs its own tuning with the hue held (re-tuned with hue fixed to ±5°: 10.0 for
Instrument day, 6.6 for Folio night). So the theme file should hold both modes' hex values, not derive one from
the other at run time (my conclusion).

**Contrast targets.**
- WCAG 2.2: text 4.5:1 (large text 3:1) (memory for 1.4.3); graphical objects needed to understand content
  3:1 against adjacent colours; thin, anti-aliased lines render fainter than their nominal colour, so use
  stronger colours or avoid very thin lines; chart lines that rarely overlap need not contrast with each other
  (opened, https://www.w3.org/WAI/WCAG22/Understanding/non-text-contrast.html ).
- APCA (the WCAG 3 candidate): Lc 75 minimum for body text around 18 px/400; Lc 60 for other content text; Lc 45
  for large text and fine pictograms; Lc 30 the floor for any text or meaningful non-text (summary; sources
  disagree on the exact table, https://www.github.com/Myndex/SAPC-APCA/blob/master/documentation/WhyAPCA.md ).
- For the stage (my targets): ink on ground ≥ 12:1 and Lc ≥ 90; any hue used for a 14 px label ≥ 4.5:1 (Lc ≥ 60);
  any hue used only for strokes ≥ 3:1 at a stroke of at least 2.5 px (my figure: anti-aliasing eats a 1 px line);
  grid ≈ 1.2 to 1.4:1 (it should almost vanish); axes ≥ 3:1. APCA is harsher than WCAG on dark grounds: a hue at
  5:1 on dark is only Lc 38 to 45, so on a dark ground category-coloured *small* labels are weaker than the WCAG
  number suggests.

## 4. Typefaces

The pairing problem: MathJax's TeX fonts (Computer Modern) have a light, high-contrast serif with a large x-height
relative to their weight. A label beside them should either *be* the same family (a Computer Modern text face) or
be a clearly different, sturdy sans that does not compete.

Worth knowing: the tutor uses MathJax 3.2.2 (TeX fonts only). **MathJax 4 ships eleven math fonts: newcm (its new
default, New Computer Modern), stix2, fira, modern, asana, tex, and the Gyre bonum, dejavu, pagella, schola,
termes** (opened, https://docs.mathjax.org/en/latest/output/fonts.html ). So a theme could change the math font
to match its label face (Fira Sans with Fira Math, STIX Two Text with STIX Two Math, New Computer Modern with
itself). That is a real lever for identity, and a cost: the formula band's layout would see new metrics.

| face | licence | small sizes | italic | tabular figures | pairs with | who uses it | weaknesses |
|---|---|---|---|---|---|---|---|
| **Inter** (4.x) | OFL (memory) | built for screens; `opsz` axis folds Display in (summary) | true italic since 4.0, a separate variable font (summary, https://github.com/rsms/inter/releases ) | `tnum` (summary, https://rsms.me/inter/ ) | any math, neutrally | Blender UI (summary), countless apps | so common it gives no identity; cold beside CM |
| **IBM Plex Sans** | OFL (memory) | good; slightly wide | true italic (memory) | yes (memory) | **IBM Plex Math**, OFL, released Dec 2024 (summary, https://npmjs.com/package/@ibm/plex-math ); not in MathJax's list | IBM; already the tutor's first choice | a corporate voice; the math font is not available to MathJax |
| **Source Sans 3** | OFL (memory) | very good, humanist | true italic (memory) | yes (memory) | Source Serif 4 (with optical sizes, memory); no math font | Adobe, many sites | plain |
| **Atkinson Hyperlegible Next** | open licence; the 2019 original is OFL (summary); OFL for Next not confirmed | designed for low vision; letters made unambiguous (I/l/1, 0/O) | 7 weights, each with italic (summary, https://fonts.adobe.com/fonts/atkinson-hyperlegible-next ) | not confirmed | a mono sibling exists (summary) | Braille Institute | quirky shapes look odd next to CM's classical italics; no math |
| **Fira Sans** | OFL (memory) | good, made for small phone screens (memory) | true italic | yes (memory) | **Fira Math** (OFL, memory) and MathJax 4's `mathjax-fira` (opened) | Mozilla; Distill's font stack (opened) | sans math is less familiar to mathematicians; heavier look |
| **Literata** | OFL (memory) | an e-reading serif with optical sizes (memory) | true italic | yes (memory) | Computer Modern-adjacent warmth | Google Play Books (memory) | a serif at 14 px on a moving stage is fragile on low-DPI screens |
| **STIX Two Text** | OFL (memory) | Times-like, sturdy | true italic | yes (memory) | **STIX Two Math** and `mathjax-stix2` (opened) | scientific publishers (memory) | looks like a journal, not a product |
| **New Computer Modern** | GUST Font Licence, some files GPL 3 with font exception in recent versions (summary, https://ctan.org/pkg/newcomputermodern ) | the "Book" weight is heavier than classic CM, better on screens (memory); a Sans and a Sans Math exist (summary) | true italic | old-style and lining, tabular not confirmed | itself; MathJax 4's default | LaTeX users | the GPL/GFL licence needs reading before bundling; CM's thin hairlines are weak on dark grounds |
| **Libertinus** Serif/Sans/Math | OFL (memory) | Linux Libertine descendant, fine at text sizes | true italic | yes (memory) | Libertinus Math; not in MathJax's list (opened, absent) | academic typesetting | math must stay TeX in MathJax, so the pairing is incomplete |

**My picks.** For a paper look: **Source Serif 4** or **STIX Two Text** for labels with the TeX fonts (a serif
label beside a serif formula reads as one page), or New Computer Modern Book if the licence is clear. For a dark
instrument look: **IBM Plex Sans** (already present, tabular figures) or **Fira Sans** with Fira Math in MathJax 4.
For maximum legibility at 14 px on any ground: **Atkinson Hyperlegible Next**, at the cost of character next to
math. Inter is the safe choice that gives no identity.

## 5. Four candidate identities

All hex values in this section are **(mine)**, found by a search over OKLCH that kept each hue near its intended
character and maximised the worst colour-blind pair, then checked. Contrast is WCAG 2 against the ground; ΔE00
worst pairs are among the seven categories, and the accent's distance to its nearest category (normal vision) is
given separately: Folio 23.5, Instrument 28.4, Cyanotype 23.3, Transit 23.9. The re-tuned second modes (Folio
night, Instrument day) were scored with the accent counted as an eighth colour.

### A. Folio (light) — the default I would choose

**Idea:** Byrne's Euclid made a working page: cream paper, ink, and figures whose colours are their names; the
tutor's spoken keyword in the subtitle is tinted like Byrne's coloured glyphs in his text. From Byrne (1847),
Tufte, and Distill's figure-as-paragraph.

| role | hex | contrast on ground |
|---|---|---|
| ground (app and stage) | `#F4EFE4` | – |
| ink | `#1F1B16` | 14.9:1 (APCA Lc 95) |
| soft ink (captions, axis numbers) | `#5E564B` | 6.3:1 |
| axis lines | `#8C8274` | 3.3:1 |
| grid | `#DDD5C5` | 1.27:1 |
| accent: pointer and "now" | `#E8B400` highlighter (a fill and a halo; the dot itself in ink) | 1.7:1 (a fill, by design) |

Categories, in order: Prussian blue `#023E70` 9.5:1; carmine `#C10746` 5.4:1; ochre-tan `#B08058` 3.0:1;
green `#2F8573` 3.9:1; plum `#715370` 5.8:1; rose `#DE57AA` 3.0:1; oxblood `#6A2A1E` 9.3:1.
Worst pairs ΔE00: normal 19.5 (carmine/oxblood), deutan 11.6, protan 11.8, tritan 11.6 (better than Okabe-Ito on
every count). Labels in categories 3, 4 and 6 are below 4.5:1: in Folio a label is set in ink with a colour mark
(an underline or a swatch), and only strokes and fills take the hue.

- Label typeface: Source Serif 4 (or STIX Two Text), with the TeX fonts as now.
- Line: 2.5 px strokes, 1 px hairline grid, square ends and mitred corners; boxes not rounded (a page, not an app);
  shapes filled at 15% of their hue, as Byrne's are filled.
- Motion signature: things are inked, a stroke drawn by a pen, then the wash of fill floods in a beat later; the
  pointer is a highlighter swipe that fades.
- Modes: light, and **Folio night** for a dark room: ground `#1C1915`, ink `#EDE6D6` (14.1:1), soft `#A89F8F`
  (6.7:1), axes `#76705F` (3.6:1), grid `#332E27`, accent `#F2C230` (10.5:1); categories, same hues re-tuned:
  `#8FB8F0 #E9407B #C1A199 #60C0B4 #D9BBD1 #B57692 #DD8280`, all ≥ 4.5:1, worst dichromat pair 6.6 (weaker).
- What could go wrong: a bright screen at night (hence the night mode, which is the weaker palette); saved videos
  look unlike every other maths video (good for identity, may feel "un-YouTube"); 3D surfaces need lighting
  designed for a light ground; the ochre and rose strokes at 3:1 need the 2.5 px minimum; the highlighter accent
  is a new pointer drawing, not a colour swap.

### B. Instrument (dark, with a daylight version)

**Idea:** the stage as an instrument's screen: a black panel, off-white legends, colour only where something maps
to something, one signal orange for "now". From Teenage Engineering's OP-1, avionics glass displays and the NASA
manual's single red.

| role | hex | contrast |
|---|---|---|
| ground | `#141414` (neutral, not blue) | – |
| ink | `#ECE9E2` | 15.2:1 (Lc −93) |
| soft ink | `#9A968E` | 6.3:1 |
| axis | `#6A6862` | 3.3:1 |
| grid | `#262626` | 1.2:1 |
| accent | signal orange `#FF5B1F` | 5.9:1 |

Categories: blue `#3F86F0` 5.2:1; green `#30BD8D` 7.7:1; yellow `#F2D04B` 12.2:1; pink `#F474B2` 7.0:1; ice
`#B9F1F5` 14.9:1; lavender `#B4A8EE` 8.6:1; warm grey `#8E877C` 5.2:1. All pass 4.5:1. Worst pairs: normal 21.1,
deutan 8.7 (green/grey), protan 11.9, tritan 13.9.

- Label typeface: IBM Plex Sans (already in the repo's font list) with tabular figures; Plex Mono for code.
- Line: 2 px, round caps, small radius (4 px) on boxes; ticks instead of gridlines where possible; numbers set
  tabular.
- Motion signature: quick and mechanical: things snap in with a short overshoot like a needle settling, values
  count up, the pointer is an orange cursor that leaves a short phosphor trail.
- Modes: dark, and **Instrument day** (the OP-1's grey body): ground `#E8E6E1`, ink `#161616` (14.5:1), soft
  `#5C5A55` (5.5:1), axis `#7E7B74` (3.4:1), accent `#E8480C` (3.1:1); categories `#2F6FD0 #006D54 #9A7E4E
  #BE4579 #04929A #674B8C #423E3D`, all ≥ 3:1, worst dichromat pair 10.0.
- What could go wrong: it is still a dark ground with bright marks, so in a quick glance it is the nearest of the
  four to 3Blue1Brown; the difference must come from the neutral black, the orange, the tabular type and the
  mechanical motion. A "gadget" look may feel cold for long study. An accent that is orange makes orange
  unavailable as a category.

### C. Cyanotype (dark blue)

**Idea:** a blueprint: Prussian-blue paper, white measured lines, pale chalk colours for categories. From
cyanotypes, drafting standards and dimension drawings.

| role | hex | contrast |
|---|---|---|
| ground | `#0F2B4A` | – |
| ink | `#F3F6F8` | 13.2:1 (Lc −98) |
| soft ink | `#A9BDD1` | 7.4:1 |
| axis | `#5F7FA3` | 3.5:1 |
| grid | `#1F4168` (a visible drafting grid) | 1.4:1 |
| accent | amber `#FFB000` | 7.8:1 |

Categories: cream `#FFF3C4` 12.9:1; coral `#E6687C` 4.5:1; mint `#8EF2DA` 10.8:1; pink `#FF95D1` 7.2:1; sky
`#BDE6FA` 10.8:1; violet `#A28BD1` 4.9:1; clay `#D9B0AF` 7.4:1. Worst pairs: normal 17.5, deutan 8.6, protan 8.6,
tritan 8.8 (the weakest of the four).

- Label typeface: a technical sans, IBM Plex Sans Condensed or Fira Sans; formulas in white TeX.
- Line: one hairline weight (1.25 px) for construction and one heavy (3 px) for the object; arrowheads as on
  dimension lines; no fills, or fills at 10%.
- Motion signature: drafted: a faint construction line runs across first, then the real line is drawn over it.
- Modes: dark only (the light inverse, brown Van Dyke prints, is a different look).
- What could go wrong: the blue ground eats every blue, so the palette is pastel and its worst pair is the lowest
  here; a blue field for an hour is tiring for some (my guess, no source); it is a strong costume, which may tire
  sooner than a neutral one.

### D. Transit (light, Swiss)

**Idea:** every lesson as a transit diagram: white-grey ground, black Grotesk type, thick saturated lines at
fixed angles, things as stations. From the Vignelli map, Unimark signage and Mini Metro.

| role | hex | contrast |
|---|---|---|
| ground | `#F5F5F2` | – |
| ink | `#111111` | 17.3:1 (Lc 99) |
| soft ink | `#5F6062` | 5.8:1 |
| axis | `#85868A` | 3.3:1 |
| grid | `#E2E2DE` | 1.2:1 |
| accent | ink itself: a black "you are here" ring with a white core | 17.3:1 |

Categories: red `#C60052` 5.5:1; green `#129C86` 3.1:1; blue `#224871` 8.6:1; orange `#D9763A` 2.9:1; yellow
`#C9A200` 2.2:1; purple `#A8649F` 3.9:1; brown `#785F5E` 5.3:1. Worst pairs: normal 20.8, deutan 7.3
(orange/yellow), protan 10.2, tritan 12.4. Orange and yellow are below 3:1 and are only usable as thick lines
(≥ 5 px) with labels in ink, as on the real map.

- Label typeface: Inter (or Atkinson Hyperlegible Next) in medium weight, tabular figures.
- Line: thick (5 px) lines, round joins, routes at 0°/45°/90° where the layout allows, stations as white dots
  with ink rings.
- Motion signature: lines extend like a train along their route, stations pop in as it passes.
- Modes: light, with a night map (black ground) possible later.
- What could go wrong: the angle rule fights curves, plots and 3D (most of mathematics is not a network); thick
  lines crowd a busy stage and the overlap checker; yellow and orange fail contrast; Inter gives the least
  identity of any choice here.

### Comparison

| | ground | ink : ground | hues ≥ 4.5:1 | worst dichromat ΔE00 | evidence for small text | distance from 3B1B |
|---|---|---|---|---|---|---|
| today | slate `#161B26` | 14.5 | 7 of 7 | 1.6 | weaker (dark) | none |
| Folio | cream | 14.9 | 4 of 7 (strokes all ≥ 3) | 11.6 | stronger (light) | far |
| Instrument | black | 15.2 | 7 of 7 | 8.7 | weaker (dark) | nearest |
| Cyanotype | Prussian blue | 13.2 | 7 of 7 | 8.6 | weaker (dark) | far |
| Transit | white-grey | 17.3 | 3 of 7 | 7.3 | stronger (light) | far |

**Which one as the default, and why.** Folio. It is the only one whose idea is the tutor's own rule (Byrne: a
thing is its colour, and the words point at it in that colour); its palette scored best for colour-blind
viewers; a light ground is what the polarity research favours for small labels and fine formulas; Computer
Modern was made for paper, so the formulas stop looking pasted on; and nobody would mistake it for a 3Blue1Brown
frame. Ship Folio and Folio night together, switched by the Mac's light or dark appearance, so the learner never
chooses. Instrument is the strongest second preset (it is the closest to what users have now, and it fixes the
colour-blind collision); Cyanotype and Transit are better as experiments than presets.

**Before building any of them (what I would test):** render the same five real lessons in each (`--record`),
look at frames side by side, run the overlap checker (thicker lines change it), and ask the friends which they
would study with for an hour. The numbers above say which palettes are distinct; they say nothing about which
look people will want to come back to.

## Sources (as marked above)

Opened: manim default_config.yml and constants.py (github.com/3b1b/manim); Tol's schemes
(sronpersonalpages.nl/~pault); Carbon colour palettes (carbondesignsystem.com); Mathôt and Ivanov 2019
(pmc.ncbi.nlm.nih.gov/articles/PMC6925951); WCAG 2.2 Understanding 1.4.11 (w3.org); Desmos API v1.13 docs;
Tufte CSS (github.com/edwardtufte/tufte-css); Distill template CSS (github.com/distillpub/template);
d3-scale-chromatic categorical sources (github.com/d3/d3-scale-chromatic); MathJax fonts
(docs.mathjax.org/en/latest/output/fonts.html); Ciechanowski, Curves and Surfaces (text only).
Summaries only: the polarity papers (Piepenbrock et al. 2013, 2014; Dobres et al. 2017), the dark-mode fatigue
studies, signalling meta-analyses, Ozcelik et al. 2009, emotional design, Okabe-Ito hex values, Wong 2011,
APCA tables, Kurzgesagt, Brilliant, NASA, Vignelli/MTA, Mini Metro, OP-1, phosphors, Inter, Plex Math, Atkinson
Hyperlegible Next, New Computer Modern. Refused: c82.net (403), observablehq.com blog (429), personal.sron.nl
(moved). Not found: anything on Primer's style.
