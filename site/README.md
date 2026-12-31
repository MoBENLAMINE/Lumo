# Nilo's website

The pages served by GitHub Pages from `docs/`. Edit here, then build:

    cd site && npm install && npm run build
    node build.mjs preview /tmp/preview   # each page as one file that opens by itself

- `strings.mjs`: every word of the home page, in French, English and Arabic.
- `privacy.mjs`: the privacy policy. Update it, and its date, whenever the app contacts something new.
- `static/app.js`: the day (one row of `DAY` per section), the scrolling, the island and the demos.
- `static/nilo.js`, `static/clothes.js`: the mascot, with the same numbers as `qml/Mascot.qml` and `qml/Clothes.js`.
- `static/app/`: pictures of the real app. Fonts are under the SIL Open Font License (`static/fonts/OFL.txt`).
