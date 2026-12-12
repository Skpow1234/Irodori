# Irodori - Security notes

## Security notes

- Style render must bound output buffers (no unbounded ANSI growth).
- Do not interpret OSC hyperlinks or title sequences from untrusted strings
  unless explicitly opted in later.
