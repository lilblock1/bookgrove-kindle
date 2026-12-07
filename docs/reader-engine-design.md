# Independent reader-engine plan

BookGrove will own its reader engine. FBInk is used only as a low-level E Ink framebuffer drawing and refresh dependency.

## EPUB pipeline

1. Container/ZIP layer: read META-INF/container.xml, locate the OPF package, then walk manifest and spine in reading order. Choose a small independently licensed ZIP implementation or a verified compatible library. Reject malformed entries safely and limit decompressed sizes.
2. Metadata and cover extraction: read title, creators, language and available series metadata, and find the cover-image manifest item. Cache extracted, grayscale-optimized covers under /mnt/us/bookgrove/cache/; never rewrite the original EPUB.
3. XHTML parsing: handle paragraphs, headings, emphasis, links, block quotes, images and lists with a real parser, not regular expressions that strip markup.
4. Pagination: lay out words using explicit font metrics, margins and line spacing. Persist a stable chapter/element/offset location rather than only a page number.
5. Reading UI: support margins, line spacing, font scale/family, hyphenation, alignment, page progress, touch zones, bookmarks and per-book profiles.
6. Persistence: store last location and bookmarks in app-owned metadata files. Restart/recovery must never modify the source book.

## PDF pipeline

PDF requires a dedicated renderer. The alpha does not claim PDF support. Before choosing one, verify licensing and that it can be cross-built without requiring a newer C library than Kindle supplies.

## Display and interaction constraints

- Start with a logical 600 x 800 layout scaled to the detected framebuffer dimensions.
- Draw screens without refreshing each element, then request a deliberate E Ink refresh.
- Avoid animations, gradients and fast repaint loops.
- Calibrate touch coordinate orientation against the device's evdev axes, including axis swap/mirror quirks.
- Keep startup manual until rendering, touch, exit, sleep/wake and recovery are proven on hardware.
