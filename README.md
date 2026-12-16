# PPM Shaders
Just a simple little exercise brought on by [Tsoding's video on the PPM format](https://youtu.be/xNX9H_ZkfNE)

I thought I'd try to replicate what he had done in his video.\
I then thought to implement alpha transparency (since the shader already seemed to use it)\
And so scope creep decided I needed to implement support for PBM and PGM, in addition to also implementing support for PAM, because why not?\
Anyways, enjoy messing about with this code, if you want to try to render your own shaders, just modify the `shader()` function<sup>[[1]](src/main.c#L289)</sup>.

### AI Usage
I didn't use AI for this, Copilot fucking co-signed my commit because I asked it where to find the image format specifications one fucking time 😠

Usage:
```bash
main --image <image_fmt> --color <color_fmt> --resolution <width> <height> <pixel_scale> --frames <frame_count>
```
There is also the `--help` flag and shorthands for each flag: `-i`, `-c`, `-r`, `-f`, and `-h`.

Supported image formats:
| Format | CLI Argument |
|--------|--------------|
| PBM    | `PBM`        |
| PGM    | `PGM`        |
| PPM    | `PPM`        |
| PAM    | `PAM`        |

Supported color formats:
| Format | CLI Argument |
|--------|--------------|
| Black and White | `BW` |
| Black, White, and Alpha | `BWA` |
| Grayscale | `G` |
| Grayscale and Alpha | `GA` |
| Color | `RGB` |
| Color and Alpha | `RGBA` |

If you pass in a color format that doesn't work with an image format (Ex: `PPM` and `BW`), the software automatically switches to the valid color format (as all of them support a single format, except `PAM`, which supports *all* color formats).
