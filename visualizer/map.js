// Initialize Leaflet map centered on IIT Kharagpur
const map = L.map('map').setView([22.3149, 87.3105], 15);

// OpenStreetMap tile layer (free, no API key needed)
L.tileLayer('https://{s}.tile.openstreetmap.org/{z}/{x}/{y}.png', {
    maxZoom: 19,
    attribution: '© OpenStreetMap contributors'
}).addTo(map);

let currentRouteLayer = null;

// Handle file upload
document.getElementById('geojson-upload').addEventListener('change', function(event) {
    const file = event.target.files[0];
    if (!file) return;

    const reader = new FileReader();
    reader.onload = function(e) {
        try {
            const geojson = JSON.parse(e.target.result);

            // Remove existing route if there is one
            if (currentRouteLayer) {
                map.removeLayer(currentRouteLayer);
            }

            // Draw route as red polyline
            currentRouteLayer = L.geoJSON(geojson, {
                style: {
                    color: '#FF0000',
                    weight: 5,
                    opacity: 0.8
                }
            }).addTo(map);

            // Auto-fit map bounds to the route
            map.fitBounds(currentRouteLayer.getBounds());

            // Extract and display stats from properties
            const props = geojson.features[0].properties;
            const statsSpan = document.getElementById('stats');
            statsSpan.innerHTML = `
                Distance: ${props.total_distance_km.toFixed(3)} km<br/>
                Waypoints: ${props.node_count} nodes
            `;
            
            // Add a popup on the line itself
            currentRouteLayer.bindPopup(`Route Length: ${props.total_distance_km.toFixed(3)} km`).openPopup();

        } catch (err) {
            alert('Error parsing GeoJSON: ' + err.message);
        }
    };
    reader.readAsText(file);
});
