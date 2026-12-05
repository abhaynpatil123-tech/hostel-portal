// DYPCOE Hostel Portal - room allocation + mess expense tracker
// Zero-dependency C++17 HTTP server. Build: g++ -O2 -std=c++17 main.cpp -o hostel
#include <bits/stdc++.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <unistd.h>
#include <csignal>
#if __has_include(<curl/curl.h>)
#include <curl/curl.h>
#define HAVE_CURL 1
#endif
using namespace std;

string DATA = "data/", PUB = "public/", ADMIN;

string readFile(const string& p) { ifstream f(p, ios::binary); stringstream s; s << f.rdbuf(); return s.str(); }
bool exists(const string& p) { ifstream f(p); return f.good(); }
void writeFile(const string& p, const string& c) { ofstream f(p, ios::binary | ios::trunc); f << c; }
vector<string> split(const string& s, char d) { vector<string> r; string t; stringstream ss(s); while (getline(ss, t, d)) r.push_back(t); return r; }
string clean(string s) { for (auto& c : s) if (c == '|' || c == '\n' || c == '\r') c = ' '; return s; }
string esc(const string& s) { string o; for (char c : s) { if (c == '"' || c == '\\') { o += '\\'; o += c; } else if ((unsigned char)c < 32) o += ' '; else o += c; } return o; }
string urldec(const string& s) {
  string o;
  for (size_t i = 0; i < s.size(); i++) {
    if (s[i] == '+') o += ' ';
    else if (s[i] == '%' && i + 2 < s.size()) { o += (char)strtol(s.substr(i + 1, 2).c_str(), 0, 16); i += 2; }
    else o += s[i];
  }
  return o;
}
map<string, string> form(const string& b) {
  map<string, string> m;
  for (auto& kv : split(b, '&')) { auto p = kv.find('='); if (p != string::npos) m[urldec(kv.substr(0, p))] = urldec(kv.substr(p + 1)); }
  return m;
}

struct Room { string no; int cap; };
struct Student { int id; string name, roll, room, pin; };
struct Meal { int sid; string date, meal; int price; };

vector<Room> loadRooms() {
  if (!exists(DATA + "rooms.txt")) { // seed: 3 floors x 8 rooms, 3 beds each (edit freely)
    string s;
    for (int f = 1; f <= 3; f++) for (int r = 1; r <= 8; r++) s += to_string(f * 100 + r) + "|3\n";
    writeFile(DATA + "rooms.txt", s);
  }
  vector<Room> v; stringstream ss(readFile(DATA + "rooms.txt")); string l;
  while (getline(ss, l)) { auto p = split(l, '|'); if (p.size() >= 2) v.push_back({p[0], atoi(p[1].c_str())}); }
  return v;
}
void saveRooms(const vector<Room>& v) { string s; for (auto& r : v) s += r.no + "|" + to_string(r.cap) + "\n"; writeFile(DATA + "rooms.txt", s); }
vector<Student> loadStudents() {
  vector<Student> v; stringstream ss(readFile(DATA + "students.txt")); string l;
  while (getline(ss, l)) { auto p = split(l, '|'); if (p.size() >= 4) v.push_back({atoi(p[0].c_str()), p[1], p[2], p[3], p.size() > 4 ? p[4] : string()}); }
  return v;
}
void saveStudents(const vector<Student>& v) { string s; for (auto& x : v) s += to_string(x.id) + "|" + x.name + "|" + x.roll + "|" + x.room + "|" + x.pin + "\n"; writeFile(DATA + "students.txt", s); }
vector<Meal> loadMeals() {
  vector<Meal> v; stringstream ss(readFile(DATA + "mess.txt")); string l;
  while (getline(ss, l)) { auto p = split(l, '|'); if (p.size() >= 4) v.push_back({atoi(p[0].c_str()), p[1], p[2], atoi(p[3].c_str())}); }
  return v;
}
void saveMeals(const vector<Meal>& v) { string s; for (auto& m : v) s += to_string(m.sid) + "|" + m.date + "|" + m.meal + "|" + to_string(m.price) + "\n"; writeFile(DATA + "mess.txt", s); }

map<string, int> SESS; string SBU, SBK; bool pulled = false;
string rnd() { unsigned char b[16]; ifstream f("/dev/urandom", ios::binary); f.read((char*)b, 16); string o; char h[3]; for (auto c : b) { snprintf(h, 3, "%02x", c); o += h; } return o; }
string hpin(const string& p) { unsigned long long h = 1469598103934665603ULL; for (char c : p + "|" + ADMIN) { h ^= (unsigned char)c; h *= 1099511628211ULL; } return to_string(h); }
string newPin() { string r = rnd(), p; for (int i = 0; i < 6; i++) p += char('0' + stoi(r.substr(i * 2, 2), 0, 16) % 10); return p; }
static const string B64 = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
string b64e(const string& s) { string o; unsigned v = 0; int b = -6; for (unsigned char c : s) { v = (v << 8) + c; b += 8; while (b >= 0) { o += B64[(v >> b) & 63]; b -= 6; } } if (b > -6) o += B64[((v << 8) >> (b + 8)) & 63]; while (o.size() % 4) o += '='; return o; }
string b64d(const string& s) { string o; unsigned v = 0; int b = -8; for (char c : s) { auto p = B64.find(c); if (p == string::npos) continue; v = (v << 6) + p; b += 6; if (b >= 0) { o += char((v >> b) & 255); b -= 8; } } return o; }

struct Bill { int sid; string month, date; };
vector<Bill> loadBills() { vector<Bill> v; stringstream ss(readFile(DATA + "bills.txt")); string l; while (getline(ss, l)) { auto p = split(l, '|'); if (p.size() >= 3) v.push_back({atoi(p[0].c_str()), p[1], p[2]}); } return v; }
void saveBills(const vector<Bill>& v) { string s; for (auto& b : v) s += to_string(b.sid) + "|" + b.month + "|" + b.date + "\n"; writeFile(DATA + "bills.txt", s); }
string billsJson(int sid) { string o = "["; bool first = true; for (auto& b : loadBills()) if (sid < 0 || b.sid == sid) { o += string(first ? "" : ",") + "{\"id\":" + to_string(b.sid) + ",\"month\":\"" + esc(b.month) + "\",\"date\":\"" + esc(b.date) + "\"}"; first = false; } return o + "]"; }
string entriesJson(int sid) { string o = "["; bool first = true; for (auto& m : loadMeals()) if (m.sid == sid) { o += string(first ? "" : ",") + "{\"date\":\"" + esc(m.date) + "\",\"meal\":\"" + esc(m.meal) + "\",\"price\":" + to_string(m.price) + "}"; first = false; } return o + "]"; }

// ---- optional permanent storage: snapshot of all data files kept in a free Supabase table ----
const vector<string> FILES = {"config.json", "rooms.txt", "students.txt", "mess.txt", "bills.txt"};
#ifdef HAVE_CURL
size_t wcb(char* p, size_t s, size_t n, void* u) { ((string*)u)->append(p, s * n); return s * n; }
string sbCall(const string& method, const string& path, const string& body, bool& ok) {
  CURL* c = curl_easy_init(); string out; curl_slist* h = 0;
  h = curl_slist_append(h, ("apikey: " + SBK).c_str()); if (SBK.rfind("sb_", 0) != 0) h = curl_slist_append(h, ("Authorization: Bearer " + SBK).c_str());
  h = curl_slist_append(h, "Content-Type: application/json"); h = curl_slist_append(h, "Prefer: resolution=merge-duplicates");
  curl_easy_setopt(c, CURLOPT_URL, (SBU + path).c_str()); curl_easy_setopt(c, CURLOPT_CUSTOMREQUEST, method.c_str());
  if (!body.empty()) curl_easy_setopt(c, CURLOPT_POSTFIELDS, body.c_str());
  curl_easy_setopt(c, CURLOPT_HTTPHEADER, h); curl_easy_setopt(c, CURLOPT_WRITEFUNCTION, wcb); curl_easy_setopt(c, CURLOPT_WRITEDATA, &out); curl_easy_setopt(c, CURLOPT_TIMEOUT, 10L);
  ok = curl_easy_perform(c) == CURLE_OK; long code = 0; curl_easy_getinfo(c, CURLINFO_RESPONSE_CODE, &code); if (code >= 300) ok = false; if (!ok) cerr << "database error: http " << code << " " << out.substr(0, 200) << endl;
  curl_slist_free_all(h); curl_easy_cleanup(c); return out;
}
#endif
void syncPush() {
#ifdef HAVE_CURL
  if (SBU.empty() || !pulled) return;
  string all; for (auto& f : FILES) { string c = readFile(DATA + f); if (!c.empty() && c.back() != '\n') c += "\n"; all += "@@" + f + "\n" + c; }
  bool ok; sbCall("POST", "/rest/v1/snapshot?on_conflict=id", "{\"id\":1,\"data\":\"" + b64e(all) + "\"}", ok);
  if (!ok) cerr << "sync push failed" << endl;
#endif
}
void syncPull() {
#ifdef HAVE_CURL
  if (SBU.empty()) return;
  bool ok; string r = sbCall("GET", "/rest/v1/snapshot?id=eq.1&select=data", "", ok);
  if (!ok) { cerr << "sync pull failed - saving to database disabled until restart" << endl; return; }
  pulled = true; auto p = r.find("\"data\":\""); if (p == string::npos) { cerr << "database empty, starting fresh" << endl; return; }
  auto e = r.find('"', p + 8); stringstream ss(b64d(r.substr(p + 8, e - p - 8))); string l, cur, buf;
  auto flush = [&]() { if (!cur.empty() && find(FILES.begin(), FILES.end(), cur) != FILES.end()) writeFile(DATA + cur, buf); };
  while (getline(ss, l)) { if (l.rfind("@@", 0) == 0) { flush(); cur = l.substr(2); buf.clear(); } else buf += l + "\n"; }
  flush(); cerr << "data restored from database" << endl;
#endif
}

struct Resp { int code = 200; string type = "application/json"; string body; };
Resp err(int c, const string& m) { return {c, "application/json", "{\"error\":\"" + esc(m) + "\"}"}; }

string mime(const string& p) {
  auto e = p.substr(p.find_last_of('.') == string::npos ? 0 : p.find_last_of('.'));
  if (e == ".html") return "text/html; charset=utf-8"; if (e == ".css") return "text/css"; if (e == ".js") return "application/javascript";
  if (e == ".json") return "application/json"; if (e == ".svg") return "image/svg+xml"; if (e == ".png") return "image/png";
  if (e == ".jpg" || e == ".jpeg") return "image/jpeg"; if (e == ".ico") return "image/x-icon"; return "application/octet-stream";
}

Resp route(const string& method, const string& target, map<string, string>& hdr, const string& body) {
  string path = target, query;
  auto q = target.find('?'); if (q != string::npos) { path = target.substr(0, q); query = target.substr(q + 1); }
  bool admin = hdr["x-admin-key"] == ADMIN;
  auto qs = form(query);

  if (path.rfind("/api/", 0) == 0) {
    if (path == "/api/login") return admin ? Resp{200, "application/json", "{\"ok\":true}"} : err(401, "Wrong key");
    if (path == "/api/config") {
      if (method == "GET") return {200, "application/json", readFile(DATA + "config.json")};
      if (!admin) return err(401, "Admin key required");
      writeFile(DATA + "config.json", body); return {200, "application/json", "{\"ok\":true}"};
    }
    if (path == "/api/rooms") {
      auto rooms = loadRooms(); auto st = loadStudents();
      if (method == "POST") {
        if (!admin) return err(401, "Admin key required");
        auto f = form(body); string no = clean(f["room"]); int cap = atoi(f["cap"].c_str());
        if (no.empty() || cap < 1) return err(400, "Room number and capacity needed");
        for (auto& r : rooms) if (r.no == no) { r.cap = cap; saveRooms(rooms); return {200, "application/json", "{\"ok\":true}"}; }
        rooms.push_back({no, cap}); saveRooms(rooms); return {200, "application/json", "{\"ok\":true}"};
      }
      string o = "[";
      for (size_t i = 0; i < rooms.size(); i++) {
        int occ = 0; string names;
        for (auto& s : st) if (s.room == rooms[i].no) {
          if (occ++) names += ",";
          names += "{\"id\":" + to_string(s.id) + ",\"name\":\"" + esc(s.name) + "\",\"roll\":\"" + esc(s.roll) + "\"}";
        }
        o += string(i ? "," : "") + "{\"room\":\"" + esc(rooms[i].no) + "\",\"cap\":" + to_string(rooms[i].cap) + ",\"occ\":" + to_string(occ) +
             ",\"students\":[" + (admin ? names : "") + "]}";
      }
      return {200, "application/json", o + "]"};
    }
    if (path == "/api/students") {
      if (!admin) return err(401, "Admin key required");
      auto st = loadStudents();
      if (method == "POST") {
        auto f = form(body); string name = clean(f["name"]), roll = clean(f["roll"]), want = clean(f["room"]);
        if (name.empty() || roll.empty()) return err(400, "Name and roll number needed");
        for (auto& s : st) if (s.roll == roll) return err(409, "Roll number already allocated to room " + s.room);
        auto rooms = loadRooms(); string pick;
        for (auto& r : rooms) {
          int occ = 0; for (auto& s : st) if (s.room == r.no) occ++;
          if (occ < r.cap && (want.empty() || want == r.no)) { pick = r.no; break; }
        }
        if (pick.empty()) return err(409, want.empty() ? "Hostel is full" : "That room is full or does not exist");
        int id = 1; for (auto& s : st) id = max(id, s.id + 1);
        string pin = newPin(); st.push_back({id, name, roll, pick, hpin(pin)}); saveStudents(st);
        return {200, "application/json", "{\"id\":" + to_string(id) + ",\"room\":\"" + esc(pick) + "\",\"pin\":\"" + pin + "\"}"};
      }
      if (method == "DELETE") {
        int id = atoi(qs["id"].c_str()); st.erase(remove_if(st.begin(), st.end(), [&](Student& s) { return s.id == id; }), st.end());
        saveStudents(st); auto ms = loadMeals(); ms.erase(remove_if(ms.begin(), ms.end(), [&](Meal& m) { return m.sid == id; }), ms.end()); saveMeals(ms);
        return {200, "application/json", "{\"ok\":true}"};
      }
    }
    if (path == "/api/mess") {
      if (!admin) return err(401, "Admin key required");
      auto ms = loadMeals(); auto st = loadStudents();
      if (method == "POST") {
        auto f = form(body); int sid = atoi(f["id"].c_str()); int price = atoi(f["price"].c_str());
        bool ok = false; for (auto& s : st) if (s.id == sid) ok = true;
        if (!ok || price < 0 || f["meal"].empty()) return err(400, "Invalid student, meal or price");
        ms.push_back({sid, clean(f["date"]), clean(f["meal"]), price}); saveMeals(ms);
        return {200, "application/json", "{\"ok\":true}"};
      }
      if (method == "DELETE") { size_t n = atoi(qs["n"].c_str()); if (n < ms.size()) ms.erase(ms.begin() + n); saveMeals(ms); return {200, "application/json", "{\"ok\":true}"}; }
      string o = "[";
      for (size_t i = 0; i < ms.size(); i++) {
        string nm = "?"; for (auto& s : st) if (s.id == ms[i].sid) nm = s.name;
        o += string(i ? "," : "") + "{\"n\":" + to_string(i) + ",\"id\":" + to_string(ms[i].sid) + ",\"name\":\"" + esc(nm) + "\",\"date\":\"" + esc(ms[i].date) +
             "\",\"meal\":\"" + esc(ms[i].meal) + "\",\"price\":" + to_string(ms[i].price) + "}";
      }
      return {200, "application/json", o + "]"};
    }
    if (path == "/api/slogin") {
      auto f = form(body);
      for (auto& s : loadStudents()) if (s.roll == clean(f["roll"]) && !s.pin.empty() && s.pin == hpin(f["pin"])) { string t = rnd(); SESS[t] = s.id; return {200, "application/json", "{\"token\":\"" + t + "\"}"}; }
      return err(401, "Wrong roll number or PIN");
    }
    if (path == "/api/me") {
      auto it = SESS.find(hdr["x-token"]); if (it == SESS.end()) return err(401, "Please login again");
      for (auto& s : loadStudents()) if (s.id == it->second)
        return {200, "application/json", "{\"name\":\"" + esc(s.name) + "\",\"roll\":\"" + esc(s.roll) + "\",\"room\":\"" + esc(s.room) + "\",\"entries\":" + entriesJson(s.id) + ",\"bills\":" + billsJson(s.id) + "}"};
      return err(401, "Student not found");
    }
    if (path == "/api/bills") { if (!admin) return err(401, "Admin key required"); return {200, "application/json", billsJson(-1)}; }
    if (path == "/api/pay") {
      if (!admin) return err(401, "Admin key required");
      auto f = form(body); int id = atoi(f["id"].c_str()); string m = clean(f["month"]); auto b = loadBills();
      b.erase(remove_if(b.begin(), b.end(), [&](Bill& x) { return x.sid == id && x.month == m; }), b.end());
      if (f["paid"] == "1") b.push_back({id, m, clean(f["date"])});
      saveBills(b); return {200, "application/json", "{\"ok\":true}"};
    }
    if (path == "/api/resetpin") {
      if (!admin) return err(401, "Admin key required");
      int id = atoi(form(body)["id"].c_str()); auto st = loadStudents(); string np = newPin();
      for (auto& s : st) if (s.id == id) { s.pin = hpin(np); saveStudents(st); return {200, "application/json", "{\"pin\":\"" + np + "\"}"}; }
      return err(404, "No such student");
    }
    return err(404, "Unknown API");
  }
  // static files
  if (path == "/") path = "/index.html";
  if (path.find("..") != string::npos) return err(400, "Bad path");
  if (!exists(PUB + path.substr(1))) return {404, "text/plain", "Not found"};
  return {200, mime(path), readFile(PUB + path.substr(1))};
}

void handle(int fd) {
  timeval tv{5, 0}; setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof tv);
  string req; char buf[8192]; size_t hend = string::npos;
  while (hend == string::npos && req.size() < 1 << 20) {
    ssize_t n = recv(fd, buf, sizeof buf, 0); if (n <= 0) { close(fd); return; }
    req.append(buf, n); hend = req.find("\r\n\r\n");
  }
  if (hend == string::npos) { close(fd); return; }
  stringstream hs(req.substr(0, hend)); string method, target, ver, line; hs >> method >> target >> ver; getline(hs, line);
  map<string, string> hdr;
  while (getline(hs, line)) {
    auto p = line.find(':'); if (p == string::npos) continue;
    string k = line.substr(0, p), v = line.substr(p + 1);
    for (auto& c : k) c = tolower(c);
    while (!v.empty() && (v[0] == ' ')) v.erase(0, 1);
    while (!v.empty() && (v.back() == '\r')) v.pop_back();
    hdr[k] = v;
  }
  size_t clen = hdr.count("content-length") ? (size_t)atol(hdr["content-length"].c_str()) : 0;
  if (clen > (1 << 20)) { close(fd); return; }
  string body = req.substr(hend + 4);
  while (body.size() < clen) { ssize_t n = recv(fd, buf, sizeof buf, 0); if (n <= 0) break; body.append(buf, n); }
  Resp r = route(method, target, hdr, body);
  string out = "HTTP/1.1 " + to_string(r.code) + " X\r\nContent-Type: " + r.type + "\r\nContent-Length: " + to_string(r.body.size()) +
               "\r\nCache-Control: no-store\r\nConnection: close\r\n\r\n" + r.body;
  size_t sent = 0; while (sent < out.size()) { ssize_t n = send(fd, out.data() + sent, out.size() - sent, 0); if (n <= 0) break; sent += n; }
  close(fd);
  if (method != "GET" && r.code == 200 && target.rfind("/api/", 0) == 0 && target != "/api/slogin") syncPush();
}

int main() {
  ADMIN = getenv("ADMIN_KEY") ? getenv("ADMIN_KEY") : "admin123";
  int port = getenv("PORT") ? atoi(getenv("PORT")) : 8080;
  signal(SIGPIPE, SIG_IGN);
  if (getenv("SUPABASE_URL")) SBU = getenv("SUPABASE_URL"); if (getenv("SUPABASE_KEY")) SBK = getenv("SUPABASE_KEY");
  syncPull();
  int s = socket(AF_INET, SOCK_STREAM, 0), o = 1; setsockopt(s, SOL_SOCKET, SO_REUSEADDR, &o, sizeof o);
  sockaddr_in a{}; a.sin_family = AF_INET; a.sin_addr.s_addr = INADDR_ANY; a.sin_port = htons(port);
  if (bind(s, (sockaddr*)&a, sizeof a) < 0 || listen(s, 64) < 0) { perror("bind"); return 1; }
  cout << "Hostel portal running on port " << port << endl;
  while (true) { int c = accept(s, 0, 0); if (c >= 0) handle(c); }
}
