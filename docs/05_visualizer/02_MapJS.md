# 02 — visualizer/map.js

**Source file:** [visualizer/map.js](../../visualizer/map.js)
**Role:** Contains all the interactive logic for the Leaflet map — initializing the map, handling the async file upload, parsing the GeoJSON, rendering the route as a polyline, and updating the stats panel.

---

## Part 0 — Prerequisites

### Leaflet.js Core Concepts

| Leaflet API | What it does |
|---|---|
| `L.map(id)` | Creates a new interactive map inside the HTML element with that ID |
| `.setView([lat, lon], zoom)` | Sets the initial map center and zoom level |
| `L.tileLayer(url, options)` | Creates a tile layer (the background map imagery) from a URL template |
| `.addTo(map)` | Adds any Leaflet layer (tile layer, GeoJSON, marker) to the map |
| `L.geoJSON(data, options)` | Parses a GeoJSON object and creates a renderable Leaflet layer |
| `.getBounds()` | Returns the geographic bounding box of a layer |
| `map.fitBounds(bounds)` | Pans and zooms the map to fit the given bounds |
| `.bindPopup(content)` | Attaches a popup tooltip to a layer |
| `.openPopup()` | Immediately opens the attached popup |
| `map.removeLayer(layer)` | Removes a layer from the map |

### JavaScript Async File Reading

The browser's `FileReader` API reads local files asynchronously:
```text
User picks file
  → `change` event fires on <input>
    → FileReader.readAsText() is called
      → (reading happens in background)
        → FileReader.onload callback fires
          → file content is available as e.target.result
```
This is event-driven — you don't "wait" for the file; instead you register a callback that runs when reading is complete.

### Template Literals (ES6)

```javascript
`Distance: ${props.total_distance_km.toFixed(3)} km`
```
Template literals use backticks and `${}` for embedded expressions. Much cleaner than string concatenation with `+`.

---

## Part 1 — Line-by-Line Walkthrough

```javascript
const map = L.map('map').setView([22.3149, 87.3105], 15);
```
**`L.map('map')`** — **Leaflet built-in function**. Attaches a new map to the `<div id="map">` element. Returns a map object.
**`.setView([22.3149, 87.3105], 15)`** — **Leaflet built-in method**. Centers the map on IIT Kharagpur (lat 22.3149, lon 87.3105), zoom level 15. Zoom 15 ≈ city block level (good for campus-scale routing).

```javascript
L.tileLayer('https://{s}.tile.openstreetmap.org/{z}/{x}/{y}.png', {
    maxZoom: 19,
    attribution: '© OpenStreetMap contributors'
}).addTo(map);
```
**`L.tileLayer`** — **Leaflet built-in function** creating the background map layer. The URL template uses three special placeholders:
- `{s}` — subdomain (`a`, `b`, or `c`) — distributes requests across multiple servers to speed up tile loading
- `{z}` — zoom level
- `{x}`, `{y}` — tile coordinates in the XYZ tile scheme

`maxZoom: 19` — limits zoom-in depth (OpenStreetMap tiles exist up to zoom 19).
`attribution` — legal requirement when using OSM tiles — credits the OpenStreetMap contributors.
**`.addTo(map)`** — attaches this tile layer to our map object.

```javascript
let currentRouteLayer = null;
```
**User-defined variable** (module-level scope). Stores a reference to the currently displayed route layer. Initialized to `null` because no route has been loaded yet. `let` (not `const`) because this value will be reassigned each time a new file is uploaded.

```javascript
document.getElementById('geojson-upload').addEventListener('change', function(event) {
```
**`document.getElementById('geojson-upload')`** — **built-in DOM method** that finds the `<input type="file">` element by its ID.
**`.addEventListener('change', callback)`** — **built-in DOM method** that registers a function to run when the element's value changes (i.e., the user selects a file). `event` is the browser-generated event object.

```javascript
    const file = event.target.files[0];
    if (!file) return;
```
`event.target` — the `<input>` element that triggered the event. `event.target.files` — **built-in `FileList` property** — the list of selected files (an array-like object). `[0]` gets the first file. Guard against null (user dismissed the dialog without selecting).

```javascript
    const reader = new FileReader();
    reader.onload = function(e) {
```
**`new FileReader()`** — **built-in browser API**. Creates an object capable of reading file contents asynchronously. `reader.onload` — a **built-in callback property** that is called when `readAsText` finishes. `e` is the load event; `e.target.result` contains the file's text content.

```javascript
        const geojson = JSON.parse(e.target.result);
```
**`JSON.parse`** — **built-in JavaScript global function** that converts a JSON string into a JavaScript object. `e.target.result` is the raw text content of the `.geojson` file.

```javascript
        if (currentRouteLayer) {
            map.removeLayer(currentRouteLayer);
        }
```
**Cleanup.** Before drawing the new route, remove any previously displayed route. `map.removeLayer` — **Leaflet built-in method**.

```javascript
        currentRouteLayer = L.geoJSON(geojson, {
            style: {
                color: '#FF0000',
                weight: 5,
                opacity: 0.8
            }
        }).addTo(map);
```
**`L.geoJSON(data, options)`** — **Leaflet built-in function**. Automatically reads the GeoJSON `LineString` geometry and renders it. The `style` option configures the polyline appearance:
- `color: '#FF0000'` — bright red in hex RGB
- `weight: 5` — line thickness in pixels
- `opacity: 0.8` — 80% opacity (slightly transparent)

The return value is a Leaflet layer stored in `currentRouteLayer` for later removal.

```javascript
        map.fitBounds(currentRouteLayer.getBounds());
```
**`currentRouteLayer.getBounds()`** — **Leaflet built-in method** that computes the geographic bounding rectangle of the route (the smallest lat/lon box that contains all route points).
**`map.fitBounds(...)`** — **Leaflet built-in method** that pans and zooms the map so the entire route is visible with some padding. This auto-navigation is essential UX — without it, the user would have to manually pan to find the route.

```javascript
        const props = geojson.features[0].properties;
        const statsSpan = document.getElementById('stats');
        statsSpan.innerHTML = `
            Distance: ${props.total_distance_km.toFixed(3)} km<br/>
            Waypoints: ${props.node_count} nodes
        `;
```
**Property extraction.** `geojson.features[0]` — accesses the first (and only) feature in our FeatureCollection. `.properties` — the GeoJSON properties object set by `GeoJSONExporter`. `props.total_distance_km.toFixed(3)` — **built-in `Number` method** that formats to 3 decimal places. `statsSpan.innerHTML` — **built-in DOM property** that sets the HTML content of the `<span id="stats">` element.

```javascript
        currentRouteLayer.bindPopup(`Route Length: ${props.total_distance_km.toFixed(3)} km`).openPopup();
```
**`bindPopup`** — **Leaflet built-in method** that attaches a popup tooltip to the route layer.
**`.openPopup()`** — **Leaflet built-in method** that immediately shows the popup. Chained because both methods return the layer object.

```javascript
    } catch (err) {
        alert('Error parsing GeoJSON: ' + err.message);
    }
    reader.readAsText(file);
```
The `catch` block handles malformed JSON (e.g., a corrupted `.geojson` file). `alert` — **built-in browser function** showing a modal dialog. `reader.readAsText(file)` — **built-in `FileReader` method** that begins the asynchronous read. When complete, the `onload` callback defined above fires.

---

## Part 2 — Event Flow Diagram

```text
User picks route.geojson
        │
        ▼
  'change' event fires
        │
        ▼
  FileReader.readAsText(file)
        │
    (async read)
        │
        ▼
  reader.onload fires
        │
  JSON.parse(text) → geojson object
        │
  removeLayer(old route)
        │
  L.geoJSON(geojson) → red polyline
        │
  map.fitBounds(route bounds)
        │
  Update #stats innerHTML
        │
  bindPopup + openPopup
        │
        ▼
  Route visible on map ✅
```

---

## Key Takeaways

| Concept | Detail |
|---|---|
| `L.map` + `setView` | Map init with geographic center and zoom |
| `L.tileLayer` with `{s}/{z}/{x}/{y}` | Standard XYZ tile URL template; free OSM tiles |
| `FileReader.onload` | Async callback — runs when file is fully read into memory |
| `JSON.parse` | Converts file text string to usable JavaScript object |
| `L.geoJSON` with `style` | One call renders the entire route polyline from GeoJSON |
| `fitBounds` | Auto-zooms to route — no manual navigation needed |
| `bindPopup().openPopup()` | Method chaining — Leaflet API returns `this` |
