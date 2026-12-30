# The package's images

*(Español: [ASSETS.es.md](ASSETS.es.md))*

**There is nothing you have to do here.** The images that are missing are drawn while packaging: a blue background with the sign for
infinity. The ones on the consoles this was tested on show artwork that is not ours, so they are not here ([`../NOTICE.md`](../NOTICE.md)).

## Putting your own

1. Create the folder `C:\zdoi\zelda-dungeons-of-infinity-xbox\package\Mosaicos` (tiles) and copy your PNG files into it, with the names in
   the table. The ones you do not put are drawn.
2. Make the package again, step 5 of [INSTALL.md](INSTALL.md#5-the-package), with a **higher** `-Version`: with the same one, the console
   keeps the old images.

| File | Size | What the console does with it |
|---|---|---|
| `Square150x150Logo.png` | 300×300 | **The tile you see** in My games & apps |
| `SplashScreen.png` | 1240×600 | **The loading screen**, for a couple of seconds. Then, black until the game's first picture |
| `Square44x44Logo.png` | 88×88 | The small icon, in lists |
| `StoreLogo.png` | 100×100 | The package's logo |
| `Square71x71Logo.png`, `Square310x310Logo.png` and `Wide310x150Logo.png` | 142×142, 620×620 and 620×300 | The other sizes of the tile |

The first two are the ones that matter. Things that are easy to get wrong:

- **Twice what the name says.** On a 4K television the console shows them at that size, and one of the size in the name would have to be
  stretched.
- **What is around the loading screen** takes the color most repeated along the top edge of that image, so that its frame does not show.
  An image with a plain background blends in best.
- **No text inside the file.** A PNG exported by a screenshot tool can carry a path or a machine name, which is a strange thing to
  hand over along with an image.

To go back to the plain ones, delete that folder. Git ignores what you put in it, so updating this repository does not touch it.
