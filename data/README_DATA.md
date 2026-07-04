# Fetching Real OpenStreetMap Data

While the `sample.osm` file in this directory is a small, synthetic dataset used for unit tests, you can easily download real road networks for any city using the Python `osmnx` library.

### 1. Install `osmnx`
Make sure you have Python installed, then run:
```bash
pip install osmnx
```

### 2. Download a City's Road Network
You can run a quick python script to pull the driveable road network for a specific region. For example, to get IIT Kharagpur:

```python
import osmnx as ox

# Define the place you want to route in
place = 'IIT Kharagpur, India'

# Download the drivable road network
G = ox.graph_from_place(place, network_type='drive')

# Save it to the OSM format in this folder
ox.save_graphml(G, 'kharagpur.osm')
```

### 3. Route Through the Network!
Once downloaded, run the router application from the root build folder:
```bash
./build/apps/osm_router data/kharagpur.osm <source_osm_id> <dest_osm_id>
```
*(You can find valid OSM Node IDs to test with by looking inside the `.osm` file or using online OSM tools).*
