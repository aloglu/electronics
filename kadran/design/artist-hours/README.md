# Artist Hours

Design of five watch faces for Kadran. Each painting tells the time in its own way.
This is a browser preview. The faces are not in the firmware yet.

| Artist | Painting | The time |
| --- | --- | --- |
| Lichtenstein | Masterpiece | Hour and minutes in two speech bubbles |
| Van Gogh | Sunflowers | Painted on the vase, below the signature |
| Magritte | The Treachery of Images | "Ceci n'est pas 10 h 24." |
| Monet | Impression, Sunrise | The reflection of the sun |
| Hokusai | The Great Wave | A title box in the sky |

## Build

```
python3 build.py
```

Open `build/index.html` in a browser.

## Pictures that are not here

The works of Lichtenstein and Magritte have copyright, so their pictures are not in this repository.
Without them, the build leaves out those two faces. To include them, put these files in `assets/`:

- Lichtenstein: `masterpiece.jpg`, `atlas.png`, `glyphs.json`
- Magritte: `pipe.jpg`

The paintings of Van Gogh, Monet and Hokusai are in the public domain.
The brush numerals on the Hokusai face come from the Yuji Boku font (SIL Open Font License).
