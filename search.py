import os
import sys

search_str = 'Aaryan'
ignore_dirs = {'.git', '.gemini', 'build', '_deps'}
project_root = r'c:\Users\Aaryan agrawal\OneDrive - iitkgp.ac.in\Desktop\Projects\DSA\OSM_routing_engine'

results = []
for root, dirs, files in os.walk(project_root):
    dirs[:] = [d for d in dirs if d not in ignore_dirs]
    for file in files:
        if file.endswith('.py'): continue
        filepath = os.path.join(root, file)
        try:
            with open(filepath, 'r', encoding='utf-8') as f:
                for i, line in enumerate(f):
                    if search_str.lower() in line.lower():
                        results.append(f'{filepath}:{i+1}:{line.strip()}')
        except Exception:
            pass

for res in results:
    print(res)
