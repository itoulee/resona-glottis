# Glottis

Physical vocal tract for the [Resona Box](https://livtramusic.com/community/creator-lab). Source-filter, not a neural model. Mono Algorithm effect.

The input's pitch drives a glottal buzz (or the input itself, talkbox-style) through five cascade formants and a lip radiation filter.

## Link

`LINK` defaults to on.

- **Formants.** F1–F5 follow the vowel (A E I O U), the tract length (`GENDER`), and — while linked — the pitch shift. One octave up raises the formants about 6%.
- **Breath.** While linked, the breath you hear is `BREATH × SOURCE`. Talkbox (source at 0) has no breath noise. Full glottal uses the breath knob as set.

Turn link off and the two couplings stop. The knobs keep their values.

## On the box

Upper encoder: pick a row, click to change page (`LINK`, `TONE`, `OUT`).
Lower encoder: edit the selected row. Click resets it (or toggles `LINK`).

The screen shows F1–F5 in hertz. They move together when vowel, tract or pitch changes.

The box font has no Chinese, so the vowels are `A E I O U` (啊 诶 衣 哦 乌).

## Install

1. Creator Lab → New Project → Algorithm → Effect.
2. Replace the template files with `resona.project.json` and `src/` from this repo.
3. Build, then Install on Box.
4. In a preset, open the EFFECT tile and choose Glottis.

It takes the whole effect slot. Don't stack it with NAM in the same chain.

## License

GPL-3.0-or-later. See file headers.
