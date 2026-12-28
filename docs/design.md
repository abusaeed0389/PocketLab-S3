# Website design system

Tokens are defined once in `web/site/style.css`. The simulator page uses the same file.

| Token | Value | Use |
|---|---|---|
| `--color-accent` | `#ea580c` | Indicators: active markers, slider, spinner |
| `--color-accent-hover` | `#c2410c` | Primary button, links, focus ring |
| `--color-accent-strong` | `#9a3412` | Primary button hover |
| `--color-warning` | `#b45309` | "Connecting" status |
| `--color-border-input` | `#8a827c` | Input outlines |

Accessibility changes to the base palette:

- White 14 px text on `#ea580c` is about 3.6:1, below the WCAG AA 4.5:1, so filled buttons use `#c2410c`.
- A `#ffedd5` focus ring is almost invisible on white, so the ring uses `#c2410c`.
- Bengali text gets a taller line height but no extra letter spacing, which would break the headline stroke.

Fonts: Inter and JetBrains Mono (Latin subset, `web/site/fonts`, OFL 1.1) work offline. Bengali uses the
system's Noto Sans Bengali, Hind Siliguri or Nirmala UI.
