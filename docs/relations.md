# Irodori - Relations

## Requires

| Dependency | Kind | Min version | Linked in | Used for |
|------------|------|-------------|-----------|----------|
| none | - | - | - | Irodori has no upstream. Nothing is fetched and nothing is faked. |

Irodori does **not** depend on Kuchi. It defines its own `irodori_color_level`
enum (none / 16 / 256 / truecolor); Chakai or the app maps Kuchi's capability
level to that enum (see [contract.md](contract.md)).

---

## Layering rules

| May depend on | Must not |
|---------------|----------|
| Nothing outside the C17 standard library (pure string/width logic) | Kuchi or any other Foundation package; console / tty I/O; Chakai loop; widgets |

---

## Place in the stack

```text
Chakai / Ishidatami / Toi / Kogatana        (informational consumers)
              │
           Irodori   ← you are here
              │
     (no upstream - nothing fetched)
```

Kuchi is not part of this chain. Whoever drives Irodori (Chakai or the app)
reads Kuchi's capability level, maps it to `irodori_color_level`, and passes
that value into Irodori's degrade / render functions.

---

## Relation to other packages

The consumer rows are informational, not a promise.

| Package | Relationship |
|---------|----------------|
| **Kuchi** | No dependency. Irodori never includes Kuchi headers; mapping Kuchi's capability level to `irodori_color_level` happens in Chakai / the app, which also hands the rendered output to Kuchi to present |
| **Chakai** | (informational) `view` builds Irodori-styled buffers; maps Kuchi's capability level to `irodori_color_level` |
| **Ishidatami** | (informational) Widgets render with Irodori inside clip regions |
| **Toi** | (informational) Validation / labels styled via Irodori |
| **Kogatana** | (informational) Scriptable colorized output |
