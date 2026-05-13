#include <iostream>
#include <fstream>
#include <sstream>
#include <vector>
#include <string>
#include <map>
#include <set>
#include <algorithm>
#include <climits>
#include <stdexcept>
#include <chrono>

/* ─── Simple JSON helpers (no external deps) ─────────────── */

std::string jsonStr(const std::string& s) {
    return "\"" + s + "\"";
}
std::string jsonKV(const std::string& k, const std::string& v, bool quote = true) {
    return jsonStr(k) + ":" + (quote ? jsonStr(v) : v);
}

/* ─── Domain structs ─────────────────────────────────────── */

struct Course {
    std::string id;
    std::string name;
    std::string type;       // <--- ADDED: النوع (محاضرة، سكشن، لاب)
    std::string instructor;
    std::string group;
    int         students;
};

struct Room {
    std::string id;
    std::string name;
    int         capacity;
};

struct TimeSlot {
    std::string id;
    std::string day;
    std::string time;
};

struct Assignment {
    Course   course;
    Room     room;
    TimeSlot slot;
    bool     assigned = false;
};

/* ─── Input (hand-parsed from a minimal JSON) ────────────── */

std::string extractField(const std::string& obj, const std::string& key) {
    std::string search = "\"" + key + "\"";
    size_t p = obj.find(search);
    if (p == std::string::npos) return "";
    p = obj.find(':', p + search.size());
    if (p == std::string::npos) return "";
    ++p;
    while (p < obj.size() && obj[p] == ' ') ++p;
    if (obj[p] == '"') {
        size_t start = p + 1;
        size_t end   = obj.find('"', start);
        return obj.substr(start, end - start);
    } else {
        size_t start = p;
        size_t end   = obj.find_first_of(",}\n", start);
        return obj.substr(start, end - start);
    }
}

std::vector<std::string> splitArray(const std::string& json, const std::string& arrayKey) {
    std::vector<std::string> items;
    std::string search = "\"" + arrayKey + "\"";
    size_t p = json.find(search);
    if (p == std::string::npos) return items;
    p = json.find('[', p);
    if (p == std::string::npos) return items;
    ++p;
    int depth = 0;
    size_t start = std::string::npos;
    for (; p < json.size(); ++p) {
        if (json[p] == '{') {
            if (depth == 0) start = p;
            ++depth;
        } else if (json[p] == '}') {
            --depth;
            if (depth == 0 && start != std::string::npos) {
                items.push_back(json.substr(start, p - start + 1));
                start = std::string::npos;
            }
        } else if (json[p] == ']' && depth == 0) break;
    }
    return items;
}

struct InputData {
    std::vector<Course>   courses;
    std::vector<Room>     rooms;
    std::vector<TimeSlot> slots;
    std::string           algorithm; 
};

InputData parseInput(const std::string& json) {
    InputData data;
    data.algorithm = extractField(json, "algorithm");
    if (data.algorithm.empty()) data.algorithm = "greedy";

    for (auto& obj : splitArray(json, "courses")) {
        Course c;
        c.id         = extractField(obj, "id");
        c.name       = extractField(obj, "name");
        c.type       = extractField(obj, "type");       // <--- ADDED: استخراج النوع
        if (c.type.empty()) c.type = "Lecture";         // <--- ADDED: قيمة افتراضية لو مش موجود
        c.instructor = extractField(obj, "instructor");
        c.group      = extractField(obj, "group");
        std::string s = extractField(obj, "students");
        c.students   = s.empty() ? 30 : std::stoi(s);
        data.courses.push_back(c);
    }
    for (auto& obj : splitArray(json, "rooms")) {
        Room r;
        r.id   = extractField(obj, "id");
        r.name = extractField(obj, "name");
        std::string s = extractField(obj, "capacity");
        r.capacity = s.empty() ? 50 : std::stoi(s);
        data.rooms.push_back(r);
    }
    for (auto& obj : splitArray(json, "slots")) {
        TimeSlot t;
        t.id   = extractField(obj, "id");
        t.day  = extractField(obj, "day");
        t.time = extractField(obj, "time");
        data.slots.push_back(t);
    }
    return data;
}

/* ─── Conflict checker ───────────────────────────────────── */

bool hasConflict(const std::vector<Assignment>& timetable,
                 const Course& c, const Room& r, const TimeSlot& t)
{
    for (const auto& a : timetable) {
        if (!a.assigned) continue;
        if (a.slot.id == t.id) {
            if (a.course.instructor == c.instructor) return true; 
            if (a.room.id          == r.id)          return true; 
            if (a.course.group     == c.group)        return true; 
        }
    }
    if (r.capacity < c.students) return true; 
    return false;
}

/* ─── GREEDY ALGORITHM ───────────────────────────────────── */

std::vector<Assignment> greedy(const InputData& data) {
    std::vector<Course> sorted = data.courses;
    std::sort(sorted.begin(), sorted.end(),
              [](const Course& a, const Course& b){ return a.students > b.students; });

    std::vector<Assignment> timetable;

    for (const auto& course : sorted) {
        bool placed = false;
        for (const auto& slot : data.slots) {
            for (const auto& room : data.rooms) {
                if (!hasConflict(timetable, course, room, slot)) {
                    Assignment a;
                    a.course   = course;
                    a.room     = room;
                    a.slot     = slot;
                    a.assigned = true;
                    timetable.push_back(a);
                    placed = true;
                    break;
                }
            }
            if (placed) break;
        }
        if (!placed) {
            Assignment a;
            a.course   = course;
            a.assigned = false;
            timetable.push_back(a);
        }
    }
    return timetable;
}

/* ─── BRUTE FORCE ALGORITHM ──────────────────────────────── */

int softScore(const std::vector<Assignment>& timetable) {
    int score = 0;
    for (const auto& a : timetable) if (a.assigned) ++score;
    return score;
}

std::vector<Assignment> bruteForce(const InputData& data) {
    if (data.courses.size() > 10) {
        std::cerr << "[brute-force] Input too large (>10 courses), falling back to greedy.\n";
        return greedy(data);
    }

    int n = (int)data.courses.size();
    int m = (int)data.rooms.size() * (int)data.slots.size();

    std::vector<int> indices(n, 0);
    std::vector<Assignment> best;
    int bestScore = -1;

    while (true) {
        std::vector<Assignment> candidate;
        bool valid = true;
        for (int i = 0; i < n; ++i) {
            int ri = indices[i] % (int)data.rooms.size();
            int ti = indices[i] / (int)data.rooms.size();
            if (ti >= (int)data.slots.size()) { valid = false; break; }
            const Room&     r = data.rooms[ri];
            const TimeSlot& t = data.slots[ti];
            const Course&   c = data.courses[i];
            if (hasConflict(candidate, c, r, t)) {
                Assignment a; a.course = c; a.assigned = false;
                candidate.push_back(a);
            } else {
                Assignment a; a.course = c; a.room = r; a.slot = t; a.assigned = true;
                candidate.push_back(a);
            }
        }
        if (valid) {
            int score = softScore(candidate);
            if (score > bestScore) {
                bestScore = score;
                best = candidate;
            }
        }
        int pos = n - 1;
        while (pos >= 0) {
            indices[pos]++;
            if (indices[pos] < m) break;
            indices[pos] = 0;
            pos--;
        }
        if (pos < 0) break;
    }
    return best;
}

/* ─── JSON output ────────────────────────────────────────── */

std::string toJSON(const std::vector<Assignment>& result, const std::string& algo,
                   long long ms)
{
    std::ostringstream out;
    out << "{\n";
    out << "  " << jsonKV("algorithm", algo) << ",\n";
    out << "  " << jsonKV("elapsed_ms", std::to_string(ms), false) << ",\n";

    int assigned = 0, unscheduled = 0;
    for (const auto& a : result) { if (a.assigned) ++assigned; else ++unscheduled; }
    out << "  " << jsonKV("assigned",    std::to_string(assigned),    false) << ",\n";
    out << "  " << jsonKV("unscheduled", std::to_string(unscheduled), false) << ",\n";

    out << "  \"timetable\": [\n";
    for (size_t i = 0; i < result.size(); ++i) {
        const auto& a = result[i];
        out << "    {\n";
        out << "      " << jsonKV("course_id",   a.course.id)         << ",\n";
        out << "      " << jsonKV("course_name", a.course.name)       << ",\n";
        out << "      " << jsonKV("type",        a.course.type)       << ",\n"; // <--- ADDED: طباعة النوع
        out << "      " << jsonKV("instructor",  a.course.instructor) << ",\n";
        out << "      " << jsonKV("group",       a.course.group)      << ",\n";
        if (a.assigned) {
            out << "      " << jsonKV("room",    a.room.name)   << ",\n";
            out << "      " << jsonKV("day",     a.slot.day)    << ",\n";
            out << "      " << jsonKV("time",    a.slot.time)   << ",\n";
            out << "      " << jsonKV("status",  "assigned")    << "\n";
        } else {
            out << "      " << jsonKV("room",    "")           << ",\n";
            out << "      " << jsonKV("day",     "")           << ",\n";
            out << "      " << jsonKV("time",    "")           << ",\n";
            out << "      " << jsonKV("status",  "unscheduled") << "\n";
        }
        out << "    }" << (i + 1 < result.size() ? "," : "") << "\n";
    }
    out << "  ]\n}\n";
    return out.str();
}

/* ─── main ───────────────────────────────────────────────── */

int main(int argc, char* argv[]) {
    std::string json;

    if (argc >= 2) {
        std::ifstream f(argv[1]);
        if (!f) { std::cerr << "Cannot open " << argv[1] << "\n"; return 1; }
        json.assign(std::istreambuf_iterator<char>(f), {});
    } else {
        json.assign(std::istreambuf_iterator<char>(std::cin), {});
    }

    InputData data;
    try { data = parseInput(json); }
    catch (const std::exception& e) { std::cerr << "Parse error: " << e.what() << "\n"; return 1; }

    auto start = std::chrono::steady_clock::now();
    std::vector<Assignment> result;
    if (data.algorithm == "brute") result = bruteForce(data);
    else                           result = greedy(data);
    auto end = std::chrono::steady_clock::now();
    long long ms = std::chrono::duration_cast<std::chrono::milliseconds>(end - start).count();

    std::cout << toJSON(result, data.algorithm, ms);
    return 0;
}