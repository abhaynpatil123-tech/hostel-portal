# DYPCOE Hostel Portal (C++ backend)

## Run locally
    g++ -O2 -std=c++17 main.cpp -o hostel
    ADMIN_KEY=yourSecretKey ./hostel        # default key: admin123
    open http://localhost:8080

## Edit anything
- Website look: public/style.css, public/index.html, public/app.js
- Amenities / gate times / meal prices / rules / contact: log in on the site -> "Edit website" tab (or edit data/config.json)
- Rooms: "Allocate" tab (or data/rooms.txt, one line per room: roomNo|beds)
- Backend logic: main.cpp (recompile after changes)

## Host on Google Cloud (Cloud Run)
    gcloud auth login
    gcloud run deploy dypcoe-hostel --source . --region asia-south1 --allow-unauthenticated --set-env-vars ADMIN_KEY=yourSecretKey
Cloud Run storage is temporary: data resets on redeploy/restart. For permanent data, run it on a Compute Engine VM
(e2-micro): copy this folder, build with g++, run `ADMIN_KEY=... PORT=80 ./hostel`, or mount a Cloud Storage volume at /app/data.
CHANGE THE ADMIN KEY before going live.
