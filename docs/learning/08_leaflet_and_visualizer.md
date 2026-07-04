# 08 — Leaflet.js, Web Maps & the Visualizer

> **Context for this project:** After your C++ engine exports `route.geojson`, the final step is *seeing* the route on a real map. Your `visualizer/map.html` + `visualizer/map.js` do exactly this using **Leaflet.js**, a JavaScript mapping library, combined with **OpenStreetMap map tiles**, the **FileReader API**, and **GeoJSON rendering**. This document explains every concept and every line of code in the visualizer.

---

## Table of Contents

1. [What is a Web Map? — The Conceptual Model](#1-what-is-a-web-map--the-conceptual-model)
2. [Map Tiles — How the Background Map Works](#2-map-tiles--how-the-background-map-works)
   - 2.1 [The Tile Pyramid (Zoom Levels)](#21-the-tile-pyramid-zoom-levels)
   - 2.2 [The Tile URL Template](#22-the-tile-url-template)
   - 2.3 [Tile Providers](#23-tile-providers)
3. [What is Leaflet.js?](#3-what-is-leafletjs)
4. [CDN — How Leaflet Gets Into Your Page](#4-cdn--how-leaflet-gets-into-your-page)
5. [Your `map.html` — Every Line Explained](#5-your-maphtml--every-line-explained)
   - 5.1 [HTML Structure](#51-html-structure)
   - 5.2 [CSS Styling](#52-css-styling)
   - 5.3 [The z-index Layering Problem](#53-the-z-index-layering-problem)
6. [Your `map.js` — Every Line Explained](#6-your-mapjs--every-line-explained)
   - 6.1 [Initializing the Map](#61-initializing-the-map)
   - 6.2 [Adding the Tile Layer](#62-adding-the-tile-layer)
   - 6.3 [The FileReader API — Reading Local Files in the Browser](#63-the-filereader-api--reading-local-files-in-the-browser)
   - 6.4 [GeoJSON Rendering with `L.geoJSON()`](#64-geojson-rendering-with-lgeojson)
   - 6.5 [Auto-Fit Bounds](#65-auto-fit-bounds)
   - 6.6 [Extracting Route Stats from Properties](#66-extracting-route-stats-from-properties)
   - 6.7 [Popups](#67-popups)
   - 6.8 [Error Handling](#68-error-handling)
7. [Leaflet Coordinate Order — The Other Convention](#7-leaflet-coordinate-order--the-other-convention)
8. [How the Pieces Fit Together](#8-how-the-pieces-fit-together)
9. [Key Web APIs Used](#9-key-web-apis-used)
10. [Leaflet.js API Quick Reference](#10-leafletjs-api-quick-reference)
11. [Common Issues and Debugging](#11-common-issues-and-debugging)

---

## 1. What is a Web Map? — The Conceptual Model

A web map is made of **two independent layers** stacked on top of each other:

```
┌─────────────────────────────────────────┐
│  OVERLAY LAYER (your route)             │  ← drawn by Leaflet (L.geoJSON)
│  Red polyline connecting lat/lon points │
├─────────────────────────────────────────┤
│  BASE LAYER (map tiles)                 │  ← downloaded from tile server
│  Road names, building shapes, terrain   │
│  from OpenStreetMap                     │
└─────────────────────────────────────────┘
```

- **Base layer:** Pre-rendered image tiles that show roads, buildings, labels — the "background map." These come from a tile server (e.g., OpenStreetMap's tile server).
- **Overlay layer:** Your custom data — the route polyline, markers, popups. These are drawn on top of the base tiles by Leaflet.js using the coordinates in your GeoJSON file.

Leaflet.js manages both layers: it downloads the right tiles for the current view, positions them, and then draws your GeoJSON data on top, keeping everything aligned as the user zooms and pans.

---

## 2. Map Tiles — How the Background Map Works

### 2.1 The Tile Pyramid (Zoom Levels)

The entire world cannot be loaded as one image — it would be enormous. Instead, it is **pre-cut into small square images** called **tiles** (typically 256×256 pixels each).

At each **zoom level**, the world is divided into more tiles:

| Zoom Level | Tiles (total) | Detail Level | Typical Use |
|------------|---------------|-------------|-------------|
| 0 | 1 tile | Entire world | — |
| 1 | 4 tiles | Continents | — |
| 5 | 1,024 tiles | Countries | — |
| 10 | ~1 million | Cities | City-level |
| 15 | ~1 billion | Streets | **Your default** |
| 18 | ~69 billion | Individual buildings | Maximum detail |
| 19 | ~274 billion | Ground-level | maxZoom in your code |

Your visualizer defaults to zoom level **15** (street-level), which is ideal for viewing a routing result within a city neighborhood.

### 2.2 The Tile URL Template

```javascript
'https://{s}.tile.openstreetmap.org/{z}/{x}/{y}.png'
```

This URL template tells Leaflet how to download each tile:

| Placeholder | Meaning | Example |
|-------------|---------|---------|
| `{s}` | **Subdomain** — `a`, `b`, or `c` (load balancing across servers) | `a` |
| `{z}` | **Zoom level** (0–19) | `15` |
| `{x}` | **Column index** (left to right) | `23456` |
| `{y}` | **Row index** (top to bottom) | `14123` |

**Concrete example:** When your map shows IIT KGP at zoom 15, Leaflet computes which tiles are visible and requests URLs like:
```
https://a.tile.openstreetmap.org/15/23456/14123.png
https://b.tile.openstreetmap.org/15/23457/14123.png
https://c.tile.openstreetmap.org/15/23456/14124.png
...
```

Each URL returns a **256×256 PNG image**. Leaflet positions them in a grid to form the seamless background map. As you pan or zoom, it fetches new tiles and discards off-screen ones.

### 2.3 Tile Providers

OpenStreetMap's default tiles are free but have a [tile usage policy](https://operations.osmfoundation.org/policies/tiles/). Other providers offer different visual styles:

| Provider | Style | Cost | URL Pattern |
|----------|-------|------|-------------|
| **OSM Standard** ✓ | Classic, colorful | Free | `{s}.tile.openstreetmap.org` |
| CartoDB Positron | Light, minimal | Free tier | `cartodb-basemaps-{s}.global.ssl.fastly.net/light_all` |
| CartoDB Dark Matter | Dark mode | Free tier | `cartodb-basemaps-{s}.global.ssl.fastly.net/dark_all` |
| Mapbox Streets | Polished, modern | Free tier (API key) | `api.mapbox.com/styles/v1/...` |
| Stamen Toner | Black & white | Free | `tiles.stadiamaps.com/tiles/stamen_toner` |

Your project uses OpenStreetMap Standard — no API key needed, perfect for open-source projects.

---

## 3. What is Leaflet.js?

**Leaflet.js** is an open-source JavaScript library for interactive web maps.

- **Created by:** Volodymyr Agafonkin (2011)
- **Size:** ~42 KB gzipped — extremely lightweight
- **License:** BSD 2-Clause (very permissive)
- **Used by:** GitHub, Foursquare, Pinterest, Flickr, and thousands of other sites

**Why Leaflet (vs alternatives)?**

| Library | Size | Complexity | Best For |
|---------|------|-----------|----------|
| **Leaflet** ✓ | 42 KB | Simple API | Your use case — display a route on a map |
| OpenLayers | 400+ KB | Complex | GIS applications with advanced projections |
| Mapbox GL JS | 200+ KB | Medium | 3D maps, vector tiles, heavy customization |
| Google Maps JS | External | Medium | When you need Google's places/geocoding APIs |

Leaflet is the right choice here: you just need to show a line on a map, and Leaflet does this in ~10 lines of JavaScript.

---

## 4. CDN — How Leaflet Gets Into Your Page

```html
<link rel="stylesheet" href="https://unpkg.com/leaflet/dist/leaflet.css"/>
<script src="https://unpkg.com/leaflet/dist/leaflet.js"></script>
```

**CDN** stands for **Content Delivery Network** — a global network of servers that host popular libraries so you don't have to download and bundle them yourself.

**`unpkg.com`** is a CDN that serves any npm package. `https://unpkg.com/leaflet/dist/leaflet.js` resolves to the latest version of Leaflet's compiled JavaScript file.

**Two files are loaded:**

| File | Type | Purpose |
|------|------|---------|
| `leaflet.css` | Stylesheet | Styles for map controls (zoom buttons, attribution, popups) |
| `leaflet.js` | JavaScript | The Leaflet library — exposes the global `L` object |

After these load, you can use `L.map()`, `L.tileLayer()`, `L.geoJSON()`, etc. in your code. The `L` object is Leaflet's **namespace** — all Leaflet functions live under it.

---

## 5. Your `map.html` — Every Line Explained

### 5.1 HTML Structure

```html
<!DOCTYPE html>
```
**Document type declaration.** Tells the browser this is HTML5. Without it, browsers may enter "quirks mode" and render things unpredictably.

```html
<html>
<head>
    <title>OSM Routing Visualizer</title>
```
**Page title.** Shown in the browser tab.

```html
    <link rel="stylesheet" href="https://unpkg.com/leaflet/dist/leaflet.css"/>
    <script src="https://unpkg.com/leaflet/dist/leaflet.js"></script>
```
**Load Leaflet from CDN.** CSS first (so the map renders correctly from the start), then JS (which exposes the `L` global). Both files load synchronously — the browser waits for them before proceeding.

```html
</head>
<body>
    <div id="map"></div>
```
**The map container.** Leaflet renders inside this `<div>`. The `id="map"` is referenced by `L.map('map')` in JavaScript. Without this div, the map has nowhere to render.

```html
    <div id="controls">
        <h3>OSM Route Visualizer</h3>
        <input type="file" id="geojson-upload" accept=".geojson"/><br/>
        <span id="stats">Upload route.geojson from the output/ folder.</span>
    </div>
```
**The control panel overlay:**
- `<input type="file">` — the browser's native file picker. `accept=".geojson"` filters the file dialog to show only `.geojson` files (though the user can override this).
- `id="geojson-upload"` — referenced by `document.getElementById('geojson-upload')` in `map.js`.
- `<span id="stats">` — dynamically updated by JavaScript to show route distance and node count.

```html
    <script src="map.js"></script>
</body>
</html>
```
**Load your application JavaScript.** Placed at the end of `<body>` (not in `<head>`) so that the DOM elements (`#map`, `#controls`, etc.) are already created when `map.js` runs. If it were in `<head>`, `document.getElementById('map')` would return `null` because the div doesn't exist yet.

---

### 5.2 CSS Styling

```css
body { margin: 0; padding: 0; font-family: sans-serif; }
```
**Reset browser defaults.** Browsers add default margins/padding to `<body>` (~8px). Setting them to 0 ensures the map fills the entire viewport edge-to-edge.

```css
#map { width: 100%; height: 100vh; }
```
**Full-screen map.** `100%` width = full browser width. `100vh` = 100% of the **viewport height** (the visible area). This makes the map fill the entire browser window regardless of screen size.

**Why `vh` instead of `%`?** `height: 100%` only works if every parent element also has `height: 100%`. `100vh` is an absolute viewport unit — it always equals the browser window height, no matter what the parent is.

```css
#controls {
    position: absolute;
    top: 10px;
    right: 10px;
    background: white;
    padding: 15px;
    border-radius: 8px;
    box-shadow: 0 2px 10px rgba(0,0,0,0.2);
    z-index: 1000;
}
```
**The floating control panel:**
- `position: absolute` — positions relative to the nearest positioned ancestor (the body). This takes the element out of normal document flow and **overlays** it on top of the map.
- `top: 10px; right: 10px` — 10 pixels from the top-right corner.
- `background: white` — solid white background so map tiles don't show through.
- `border-radius: 8px` — rounded corners (purely aesthetic).
- `box-shadow` — subtle drop shadow to visually "lift" the panel above the map.

### 5.3 The z-index Layering Problem

```css
z-index: 1000;
```

**Why 1000?** Leaflet internally uses `z-index` values for its own layers (tiles, controls, popups). Leaflet's zoom buttons have `z-index: 1000` and popups use even higher values. By setting your controls to `z-index: 1000`, you ensure the panel sits **above the map tiles** (z-index ~400) but at the same level as Leaflet's built-in controls.

Without `z-index: 1000`, the control panel would appear **behind** the map tiles and be invisible/unclickable.

---

## 6. Your `map.js` — Every Line Explained

### 6.1 Initializing the Map

```javascript
const map = L.map('map').setView([22.3149, 87.3105], 15);
```

**`L.map('map')`:**
- Creates a new Leaflet map inside the `<div id="map">` element
- `'map'` is the **DOM element ID** (matches `<div id="map">`)
- Returns a `Map` object that you interact with for all subsequent operations

**`.setView([22.3149, 87.3105], 15)`:**
- Sets the initial **center** and **zoom level** of the map
- `[22.3149, 87.3105]` = **[latitude, longitude]** — IIT Kharagpur campus

> ⚠️ **Important:** Leaflet's API uses `[latitude, longitude]` order — the **opposite** of GeoJSON's `[longitude, latitude]`. This is a common source of confusion:
> - `L.map().setView([lat, lon])` — Leaflet API
> - GeoJSON `"coordinates": [lon, lat]` — GeoJSON spec
>
> Leaflet handles this conversion internally when rendering GeoJSON via `L.geoJSON()`.

- `15` = zoom level (street-level, shows individual roads and buildings)

---

### 6.2 Adding the Tile Layer

```javascript
L.tileLayer('https://{s}.tile.openstreetmap.org/{z}/{x}/{y}.png', {
    maxZoom: 19,
    attribution: '© OpenStreetMap contributors'
}).addTo(map);
```

**`L.tileLayer(url, options)`:**
- Creates a tile layer from the given URL template
- Leaflet automatically replaces `{s}`, `{z}`, `{x}`, `{y}` with the correct values as the user pans and zooms

**Options:**
- `maxZoom: 19` — prevents the user from zooming in further than level 19. OSM tiles only exist up to zoom 19; beyond that you'd get blank tiles.
- `attribution` — legally required by OpenStreetMap's license (ODbL). Leaflet displays this in the bottom-right corner of the map. Removing it violates the OSM terms of use.

**`.addTo(map)`:**
- Every Leaflet layer must be explicitly added to a map. This is the **composable pattern** — you can add and remove layers dynamically.
- Returns the layer object (for chaining or later removal).

---

### 6.3 The FileReader API — Reading Local Files in the Browser

```javascript
document.getElementById('geojson-upload').addEventListener('change', function(event) {
    const file = event.target.files[0];
    if (!file) return;

    const reader = new FileReader();
    reader.onload = function(e) {
        const geojson = JSON.parse(e.target.result);
        // ... render the GeoJSON
    };
    reader.readAsText(file);
});
```

This is the **FileReader Web API** — a browser-native mechanism for reading files that the user selects via `<input type="file">`.

**Step by step:**

1. **`addEventListener('change', ...)`** — fires when the user selects a file in the file picker. The `'change'` event triggers after the file dialog closes.

2. **`event.target.files[0]`** — the `files` property is a `FileList` (array-like). Since we accept one file, we take index `[0]`. This is a `File` object containing metadata (name, size, type) but NOT the contents yet.

3. **`if (!file) return`** — guard: if the user clicked "Cancel" in the file dialog, `files[0]` is `undefined`.

4. **`new FileReader()`** — creates a reader object. The FileReader API is **asynchronous** — it reads the file in the background and fires a callback when done.

5. **`reader.onload = function(e) { ... }`** — this callback fires when the file has been fully read into memory. `e.target.result` contains the file's contents as a string.

6. **`reader.readAsText(file)`** — starts reading the file as a UTF-8 text string. For binary files you would use `readAsArrayBuffer()`, but GeoJSON is text.

7. **`JSON.parse(e.target.result)`** — parses the text string into a JavaScript object. This is the standard way to convert a JSON string → a usable JS object.

**Why FileReader instead of `fetch()`?** The file is on the user's local disk, not a server. `fetch()` works with URLs; `FileReader` works with local files selected via `<input>`. No server or backend is needed — everything runs in the browser.

---

### 6.4 GeoJSON Rendering with `L.geoJSON()`

```javascript
currentRouteLayer = L.geoJSON(geojson, {
    style: {
        color: '#FF0000',
        weight: 5,
        opacity: 0.8
    }
}).addTo(map);
```

**`L.geoJSON(data, options)`:**
This is Leaflet's built-in GeoJSON renderer. It:
1. Reads `data.type` → identifies it as a `FeatureCollection`
2. Iterates `data.features[]`
3. For each Feature, reads `feature.geometry.type`
4. For `LineString` → draws a **polyline** connecting all coordinate pairs
5. For `Point` → draws a marker
6. For `Polygon` → draws a filled shape

**Coordinate conversion:** `L.geoJSON()` automatically handles the coordinate order difference. GeoJSON stores `[lon, lat]`; Leaflet internally uses `[lat, lon]`. The conversion is done transparently — you don't need to swap coordinates.

**Style options:**

| Property | Value | Effect |
|----------|-------|--------|
| `color` | `'#FF0000'` | Red line (hex color code) |
| `weight` | `5` | 5 pixels wide |
| `opacity` | `0.8` | 80% opaque (slightly transparent) |

Other style properties you could add: `dashArray: '10, 5'` (dashed line), `lineCap: 'round'` (rounded endpoints), `lineJoin: 'round'` (rounded corners).

**`currentRouteLayer`:**
The layer object is stored in a module-level variable so it can be **removed before adding a new route**:

```javascript
let currentRouteLayer = null;
// ...
if (currentRouteLayer) {
    map.removeLayer(currentRouteLayer);   // Remove old route
}
currentRouteLayer = L.geoJSON(geojson, ...).addTo(map);   // Add new route
```

Without this, uploading a second file would draw a new route **on top of** the old one, creating visual clutter.

---

### 6.5 Auto-Fit Bounds

```javascript
map.fitBounds(currentRouteLayer.getBounds());
```

**`getBounds()`:** Returns a `LatLngBounds` object — a rectangle defined by the southwest and northeast corners of the route. Computed from the minimum and maximum lat/lon values in the GeoJSON coordinates.

**`fitBounds(bounds)`:** Automatically pans and zooms the map to fit the entire route within the visible viewport. This ensures the user always sees the full route, regardless of where the initial center was set.

**Why this matters:** The initial `setView([22.3149, 87.3105], 15)` centers on IIT KGP. But if the user routes across a different city, that initial view would show an empty map. `fitBounds()` automatically adjusts to wherever the route actually is.

---

### 6.6 Extracting Route Stats from Properties

```javascript
const props = geojson.features[0].properties;
const statsSpan = document.getElementById('stats');
statsSpan.innerHTML = `
    Distance: ${props.total_distance_km.toFixed(3)} km<br/>
    Waypoints: ${props.node_count} nodes
`;
```

**What's happening:**
1. `geojson.features[0]` — your GeoJSON has exactly one Feature (the route). `.properties` is the metadata your C++ `GeoJSONExporter` embedded:
   ```json
   "properties": {
       "total_distance_km": 0.575162,
       "node_count": 8
   }
   ```

2. `document.getElementById('stats')` — finds the `<span id="stats">` element in the HTML.

3. **Template literal** (`` ` ` ``) — a JavaScript string that supports `${expression}` interpolation. `${props.total_distance_km.toFixed(3)}` evaluates to `"0.575"`.

4. `.toFixed(3)` — rounds the number to 3 decimal places and returns a string. `0.575162.toFixed(3)` → `"0.575"`.

5. `.innerHTML` — sets the HTML content of the span. Unlike `.textContent`, `.innerHTML` parses HTML tags like `<br/>` (line break).

---

### 6.7 Popups

```javascript
currentRouteLayer.bindPopup(
    `Route Length: ${props.total_distance_km.toFixed(3)} km`
).openPopup();
```

**`bindPopup(content)`:** Attaches a popup (tooltip) to the layer. When the user clicks the route line, this popup appears showing the route distance.

**`.openPopup()`:** Immediately opens the popup without requiring a click. This gives the user instant feedback after uploading.

---

### 6.8 Error Handling

```javascript
try {
    const geojson = JSON.parse(e.target.result);
    // ... all rendering logic
} catch (err) {
    alert('Error parsing GeoJSON: ' + err.message);
}
```

The `try/catch` block protects against:
- **Malformed JSON** — `JSON.parse()` throws `SyntaxError` if the file isn't valid JSON
- **Missing properties** — accessing `.features[0].properties` on an unexpected structure throws `TypeError`
- **Invalid GeoJSON** — `L.geoJSON()` may throw if the geometry is unrecognized

`alert()` shows a browser dialog with the error message — simple but effective for a debugging tool.

---

## 7. Leaflet Coordinate Order — The Other Convention

This deserves its own section because it causes **so many bugs**:

| Context | Order | Example |
|---------|-------|---------|
| **Leaflet API** (`.setView`, `L.latLng`, `L.marker`) | `[latitude, longitude]` | `[22.3149, 87.3105]` |
| **GeoJSON spec** (coordinates arrays) | `[longitude, latitude]` | `[87.3105, 22.3149]` |
| **Your C++ GeoJSONExporter** | `[longitude, latitude]` | `[node.lon, node.lat]` |

**How Leaflet resolves this:** When you call `L.geoJSON(data)`, Leaflet **automatically swaps** the coordinate order from GeoJSON's `[lon, lat]` to its internal `[lat, lon]` representation. You do NOT need to do any conversion yourself.

**But if you manually create a marker or set a view:**
```javascript
// CORRECT — Leaflet API uses [lat, lon]:
L.marker([22.3149, 87.3105]).addTo(map);

// WRONG — this would place the marker in the wrong location:
L.marker([87.3105, 22.3149]).addTo(map);
```

---

## 8. How the Pieces Fit Together

```
┌──────────────────────────────────────────────────────────────────────┐
│                        BROWSER                                       │
│                                                                      │
│  map.html loads:                                                     │
│    1. leaflet.css (from CDN) ──► map control styles                 │
│    2. leaflet.js  (from CDN) ──► L global object                    │
│    3. map.js      (local)    ──► your application code              │
│                                                                      │
│  map.js executes:                                                    │
│    L.map('map')                                                      │
│      └── creates map in <div id="map">                              │
│    L.tileLayer(...)                                                  │
│      └── fetches PNG tiles from tile.openstreetmap.org              │
│                                                                      │
│  User uploads route.geojson:                                         │
│    <input type="file">                                               │
│      └── FileReader.readAsText()                                     │
│            └── JSON.parse() ──► JS object                           │
│                  └── L.geoJSON() ──► polyline on map                │
│                        └── fitBounds() ──► auto-zoom                │
│                        └── bindPopup() ──► distance label           │
│                                                                      │
│  User sees: route drawn on OpenStreetMap tiles with distance stats  │
└──────────────────────────────────────────────────────────────────────┘
```

---

## 9. Key Web APIs Used

Your visualizer uses several **browser-native APIs** (no frameworks, no npm):

| API | What It Does | Used For |
|-----|-------------|----------|
| **DOM API** | `document.getElementById()`, `.addEventListener()`, `.innerHTML` | Finding HTML elements, handling events, updating text |
| **FileReader API** | `new FileReader()`, `.readAsText()`, `.onload` | Reading the uploaded `.geojson` file from disk |
| **JSON API** | `JSON.parse()` | Converting GeoJSON text → JavaScript object |
| **Template Literals** | `` `text ${variable}` `` | Building dynamic strings for stats display |

All of these are built into every modern browser — no dependencies, no bundlers, no `npm install`. This is vanilla JavaScript at its simplest.

---

## 10. Leaflet.js API Quick Reference

Every Leaflet function used in your project:

```
FUNCTION                              RETURNS        WHAT IT DOES
───────────────────────────────────────────────────────────────────────
L.map('elementId')                    Map            Create map in a DOM element
.setView([lat, lon], zoom)            Map            Set center and zoom
L.tileLayer(urlTemplate, options)     TileLayer      Create background map tiles
.addTo(map)                           Layer          Add any layer to the map
L.geoJSON(geojsonObject, options)     GeoJSON Layer  Parse & render GeoJSON data
.getBounds()                          LatLngBounds   Get bounding rectangle of layer
map.fitBounds(bounds)                 Map            Auto-zoom to fit bounds
map.removeLayer(layer)                Map            Remove a layer from the map
.bindPopup(htmlContent)               Layer          Attach popup to layer
.openPopup()                          Layer          Show popup immediately
───────────────────────────────────────────────────────────────────────
STYLE OPTIONS (for L.geoJSON)
───────────────────────────────────────────────────────────────────────
color       '#FF0000'      Line color (hex)
weight      5              Line width (pixels)
opacity     0.8            Line opacity (0 = invisible, 1 = solid)
dashArray   '10, 5'        Dashed line pattern
fillColor   '#3388ff'      Polygon fill color
fillOpacity 0.2            Polygon fill opacity
───────────────────────────────────────────────────────────────────────
```

---

## 11. Common Issues and Debugging

### Map appears grey/blank
- **Cause:** Missing `leaflet.css`. Without the CSS, tiles render but are positioned incorrectly.
- **Fix:** Ensure the `<link>` tag for `leaflet.css` is present in `<head>` and loads before `leaflet.js`.

### Map shows but route doesn't appear
- **Cause 1:** GeoJSON coordinates are `[lat, lon]` instead of `[lon, lat]`. The route renders in the ocean or on the wrong continent.
- **Cause 2:** The route is far from the initial `setView` center. Check if `fitBounds()` is being called.
- **Fix:** Validate your GeoJSON at [geojson.io](https://geojson.io). Ensure your C++ exporter writes `[node.lon, node.lat]`.

### "Error parsing GeoJSON" alert
- **Cause:** The file is not valid JSON. Common C++ `ostringstream` issues: missing closing brackets, trailing commas, or non-UTF-8 characters.
- **Fix:** Open `route.geojson` in a text editor and check for syntax errors. Paste it into [jsonlint.com](https://jsonlint.com) for validation.

### Control panel hidden behind the map
- **Cause:** Missing `z-index: 1000` on `#controls`.
- **Fix:** Add `z-index: 1000` to the `#controls` CSS rule.

### Tiles fail to load (broken image icons)
- **Cause:** No internet connection (tiles are fetched from `tile.openstreetmap.org`).
- **Fix:** Map tiles require internet. For offline use, you'd need to download tiles locally using tools like `tileserver-gl`.

---

*Previous: [07 — Full Pipeline Walkthrough](./07_full_pipeline.md)*
*Back to project root: [README.md](../../README.md)*
