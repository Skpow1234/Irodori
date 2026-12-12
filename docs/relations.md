# Irodori - Relations

## Place in the stack

```text
Chakai / Ishidatami / Toi / Kogatana
              │
           Irodori   ← you are here
              │
     (optional caps from Kuchi)
```

| May depend on | Must not |
|---------------|----------|
| Optional Kuchi **capability enum** only; pure string/width OK alone | Console I/O; Chakai loop; widgets |

---

## Relation to other packages

| Package | Relationship |
|---------|----------------|
| **Kuchi** | Provides capability level; presents rendered output |
| **Chakai** | `view` builds Irodori-styled buffers |
| **Ishidatami** | Widgets render with Irodori inside clip regions |
| **Toi** | Validation / labels styled via Irodori |
| **Kogatana** | Scriptable colorized output |
