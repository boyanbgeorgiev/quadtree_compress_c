# quadtree_compress_c

A lossy image compressor written in C that recursively subdivides an image into quadrants, merging uniform regions into single-colour blocks. The compressed artifact is a custom `.qt` bitstream; PNG output is provided as a human-viewable preview only. Compression quality is controlled by a single threshold parameter.

See the full implementation plan: [docs/quadtree_compression_plan.md](docs/quadtree_compression_plan.md)

## Viewing the gallery

```bash
# generate assets first
./quadtree images/test.ppm --web-out out/web --min-size 2

# serve and open
cd out/web && python3 -m http.server 8000
# open http://localhost:8000 in a browser
```

`file://` URLs block `fetch()` of `stats.json` in most browsers — use the HTTP server.

## Measuring compression

PNG is a lossless compressor itself; its file size reflects zlib, not the quadtree. Compression is measured solely via the `.qt` bitstream — the ratio printed by the CLI is always `raw_bytes / qt_bytes`. PNG output is a human-viewable preview only and is never used as the compression metric.
