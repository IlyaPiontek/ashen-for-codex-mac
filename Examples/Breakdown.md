# Existing 1080p masters

| Film | Duration | Shots | Frames | Drawing and encoding | Total job |
|---|---|---|---|---|---|
| Gyroscope | 4 s at 24 fps | 1 | 96 | 23.150 s | 25.160 s |
| ASTRA Opening 03 | 30 s at 30 fps | 12 | 900 | 389.429 s | 391.714 s |

These are the original Apple M5 render reports from ASHEN 1.0-mac. Both used 2× spatial scale and eight shutter samples. The original jobs predate construction and triangle reporting, so those figures are unavailable. Drawing and VideoToolbox encoding overlap within each job. ASTRA’s time includes the original audio mux. The public silent edition copies the video stream without encoding it again.

Both films share C++17 geometry and animation helpers, GLSL shading and post-processing, and Python orchestration. New runs record construction timing and per-sample scene triangles in each job folder.
