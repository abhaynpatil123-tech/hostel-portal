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

## Permanent data (free Supabase database) - optional
1. Create a free project at supabase.com. In SQL Editor run:  `create table snapshot (id int primary key, data text);`
2. Project Settings -> API: copy the Project URL and the `service_role` key (keep it secret).
3. On Render -> Environment add:  SUPABASE_URL = <Project URL>   SUPABASE_KEY = <service_role key>
4. Redeploy. Students, rooms, meals, bills and website edits now survive restarts. Without these two variables the app still works but stores data in temporary files.

## Students & bills
Warden allocates a student -> a 6-digit PIN is shown once (use "Reset PIN" if lost). Students log in with roll no. + PIN.
On the last day of a month the bill is issued; students see a reminder to pay at the reception within 7 days (config.json -> billing.graceDays / payAt).
Warden: Billing tab -> view any student's bill, print it, and mark it paid when cash is received.
Gallery photos: put images in public/images/ and add "src": "images/room.jpg" to an item in config.json -> gallery.
