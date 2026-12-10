# Package and browser cache ages

Read-only metadata inventory at 2026-11-30T22:24:39+01:00. **No cache was deleted.** The date ranges below use regular-file `ctime`: the last local inode/content metadata change. They do not prove installation time or last use. Archive-preserved `mtime` can be older still; both timestamps and byte-weighted age buckets are retained in [cache-ages.json](cache-ages.json).

| Cache | Total tree size | Oldest local change | Newest local change | Files unchanged locally for at least180 days |
| --- | ---: | --- | --- | ---: |
| `ms-playwright` | 3.60GiB | 2025-10-05 | 2026-11-13 | 2.05GiB |
| `pip` | 2.13GiB | 2023-03-05 | 2026-11-29 | 1.83GiB |
| `rubocop_cache` | 0.57GiB | 2026-05-17 | 2026-11-06 | 0.07GiB |
| `puppeteer` | 0.56GiB | 2025-10-23 | 2025-10-23 | 0.56GiB |
| `yarn` | 0.44GiB | 2022-12-25 | 2022-12-25 | 0.41GiB |
| `electron` | 0.37GiB | 2025-11-24 | 2026-09-24 | 0.11GiB |
| `uv` | 0.26GiB | 2026-11-27 | 2026-11-30 | 0.00GiB |
| `node-gyp` | 0.11GiB | 2023-03-29 | 2025-10-23 | 0.11GiB |
| `composer` | 0.07GiB | 2026-06-21 | 2026-11-14 | 0.00GiB |

About5.14GiB of regular-file data has local change timestamps at least180 days old. Yarn's files date to December2022; Puppeteer's to October2025; node-gyp's newest files are from October2025. These are the oldest complete-cache candidates, but timestamps alone do not prove they are unused. Pip has1.83GiB older than180 days alongside recent downloads. Playwright has2.05GiB older than180 days alongside newer installations.

Playwright holds Chromium revisions1194/1223/1228/1243, their headless-shell counterparts, Firefox1495/1522, WebKit2215 and FFmpeg1011. Chromium1243 was changed locally on2026-11-13. Browser revisions may be required by different projects, so compare package requirements and active processes before removing a particular installation. Puppeteer's Chrome and headless-shell trees both date locally to2025-10-23. The browser-subdirectory evidence is included in the JSON.

The `uv` cache changed during this audit and contains only recent data (November27–30). Shared package/browser caches can be repopulated, with downloads or rebuilds required; no cache purge is authorized by the user's age question. The next optional housekeeping step is selecting stale package caches or obsolete browser revisions; the next game task remains the shop-navigation repair.
