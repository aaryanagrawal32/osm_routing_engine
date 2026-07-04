# 01 — visualizer/map.html

**Source file:** [visualizer/map.html](../../visualizer/map.html)
**Role:** The standalone browser interface for the routing visualizer. Loads Leaflet.js from a CDN, creates the full-screen map container, and provides a file-upload control panel for GeoJSON input.

---

## Part 0 — Prerequisites

| Concept | What it means |
|---|---|
| CDN (Content Delivery Network) | A network of globally distributed servers that host popular libraries (Leaflet, jQuery, etc.) for free. Including from CDN means no local install. |
| `<link rel="stylesheet">` | Loads a CSS file that styles HTML elements |
| `<script src="...">` | Loads and executes an external JavaScript file |
| `100vh` | CSS unit: 100% of the viewport height — makes the map fill the entire screen |
| `position: absolute` | Positions an element relative to its nearest positioned ancestor (or the viewport) |
| `z-index` | CSS stacking order: higher `z-index` elements appear in front of lower ones |

---

## Part 1 — Line-by-Line Walkthrough

```html
<!DOCTYPE html>
```
**HTML5 doctype declaration.** Tells the browser "this is a modern HTML5 page". Without it, browsers enter "quirks mode" and may render CSS differently.

```html
<html>
<head>
    <title>OSM Routing Visualizer</title>
```
`<head>` contains metadata not shown in the page body. `<title>` sets the browser tab name.

```html
    <link rel="stylesheet" href="https://unpkg.com/leaflet/dist/leaflet.css"/>
    <script src="https://unpkg.com/leaflet/dist/leaflet.js"></script>
```
Two CDN resources loaded in order:
1. **Leaflet CSS** (`<link>`) — loaded first so map tiles and controls are styled before JavaScript runs
2. **Leaflet JavaScript** (`<script>`) — the Leaflet library itself, providing the global `L` object

`unpkg.com` is a CDN that serves any npm package. The URL `unpkg.com/leaflet/dist/leaflet.js` always serves the latest stable Leaflet build.

```html
    <style>
        body { margin: 0; padding: 0; font-family: sans-serif; }
```
`margin: 0; padding: 0` removes the browser's default whitespace so the map can fill the entire screen edge-to-edge.

```html
        #map { width: 100%; height: 100vh; }
```
The `#map` div (the Leaflet map container) is set to 100% width and 100% viewport height (`100vh`). This creates the full-screen map effect.

```html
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
**The floating control panel.** `position: absolute` + `top: 10px; right: 10px` pins it to the top-right corner of the viewport. `z-index: 1000` ensures it appears on top of the Leaflet map tiles and controls (Leaflet uses z-indices in the hundreds).

```html
    </style>
</head>
<body>
    <div id="map"></div>
```
The empty `<div id="map">` is the anchor Leaflet attaches to. When `map.js` calls `L.map('map')`, Leaflet fills this div with the tile-based map canvas.

```html
    <div id="controls">
        <h3>OSM Route Visualizer</h3>
        <input type="file" id="geojson-upload" accept=".geojson"/><br/>
        <span id="stats">Upload route.geojson from the output/ folder.</span>
    </div>
```
Three elements in the control panel:
- `<h3>` — panel title
- `<input type="file">` — the native browser file picker; `accept=".geojson"` filters to only show `.geojson` files in the dialog; `id="geojson-upload"` lets `map.js` attach an event listener
- `<span id="stats">` — a text container that `map.js` will update with distance/node count after a file is loaded

```html
    <script src="map.js"></script>
```
Loads `map.js` at the END of the body. This is important — by the time this `<script>` executes, the `<div id="map">` and `<div id="controls">` elements already exist in the DOM, so `document.getElementById('map')` and `document.getElementById('geojson-upload')` will work correctly. Loading scripts in `<head>` before the DOM would cause "element not found" errors.

---

## Key Takeaways

| Concept | Detail |
|---|---|
| CDN Leaflet | Zero installation — works offline-free in any browser |
| `100vh` map | Full-screen map with zero browser chrome visible |
| `position: absolute` + `z-index: 1000` | Control panel floats on top of the map |
| `<script>` at end of body | Guarantees DOM exists before JS runs |
| `accept=".geojson"` | Browser file picker pre-filters to correct file type |
