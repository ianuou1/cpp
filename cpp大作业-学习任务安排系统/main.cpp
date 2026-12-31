#include <iostream>
#include <fstream>
#include <sstream>
#include <vector>
#include <string>
#include <algorithm>
#include <iomanip>
#include <limits>
using namespace std;

// 日期采用 YYYY-MM-DD 格式，合法日期可以直接按字符串比较先后。
struct Task {
    int id = 0;
    string course;
    string title;
    string deadline;
    int minutes = 0;
    int importance = 1; // 1~5，5最重要
    bool done = false;
};

class TaskManager {
private:
    vector<Task> tasks;
    int nextId = 1;
    const string dataFile = "tasks.csv";

    static string trim(const string& s) {
        size_t a = s.find_first_not_of(" \t\r\n");
        if (a == string::npos) return "";
        size_t b = s.find_last_not_of(" \t\r\n");
        return s.substr(a, b - a + 1);
    }

    static bool validDate(const string& d) {
        if (d.size() != 10 || d[4] != '-' || d[7] != '-') return false;
        for (int i = 0; i < 10; ++i)
            if (i != 4 && i != 7 && !isdigit(static_cast<unsigned char>(d[i]))) return false;
        int y = stoi(d.substr(0, 4)), m = stoi(d.substr(5, 2)), day = stoi(d.substr(8, 2));
        if (y < 1900 || m < 1 || m > 12) return false;
        int days[] = {31,28,31,30,31,30,31,31,30,31,30,31};
        bool leap = (y % 400 == 0 || (y % 4 == 0 && y % 100 != 0));
        if (leap) days[1] = 29;
        return day >= 1 && day <= days[m - 1];
    }

    static bool readInt(const string& prompt, int low, int high, int& value) {
        while (true) {
            cout << prompt;
            string line;
            if (!getline(cin, line)) return false;
            stringstream ss(line);
            int x; char extra;
            if ((ss >> x) && !(ss >> extra) && x >= low && x <= high) {
                value = x; return true;
            }
            cout << "输入无效，请输入 " << low << " 到 " << high << " 之间的整数。\n";
        }
    }

    static bool readText(const string& prompt, string& value) {
        cout << prompt;
        if (!getline(cin, value)) return false;
        value = trim(value);
        if (value.empty() || value.find(',') != string::npos) {
            cout << "内容不能为空，也不能包含英文逗号。\n";
            return false;
        }
        return true;
    }

    int priority(const Task& t, const string& today) const {
        // 逾期任务加 100 分；三天内到期加 60 分；七天内到期加 30 分。
        // 重要程度每级加 10 分，分数越高越优先。
        int score = t.importance * 10;
        if (t.deadline < today) score += 100;
        else if (t.deadline <= addDays(today, 3)) score += 60;
        else if (t.deadline <= addDays(today, 7)) score += 30;
        return score;
    }

    static string addDays(const string& date, int delta) {
        int y = stoi(date.substr(0,4)), m = stoi(date.substr(5,2)), d = stoi(date.substr(8,2));
        int days[] = {31,28,31,30,31,30,31,31,30,31,30,31};
        auto leap = [](int yy){ return yy%400==0 || (yy%4==0 && yy%100!=0); };
        d += delta;
        while (true) {
            days[1] = leap(y) ? 29 : 28;
            if (d > 0 && d <= days[m-1]) break;
            if (d <= 0) {
                --m; if (m == 0) { m = 12; --y; }
                days[1] = leap(y) ? 29 : 28;
                d += days[m-1];
            } else {
                d -= days[m-1]; ++m;
                if (m == 13) { m = 1; ++y; }
            }
        }
        ostringstream out;
        out << setfill('0') << setw(4) << y << "-" << setw(2) << m << "-" << setw(2) << d;
        return out.str();
    }

    void printTask(const Task& t) const {
        cout << left << setw(5) << t.id << setw(14) << t.course
             << setw(25) << t.title << setw(13) << t.deadline
             << setw(9) << t.minutes << setw(8) << t.importance
             << (t.done ? "已完成" : "未完成") << '\n';
    }

public:
    void load() {
        ifstream in(dataFile);
        if (!in) {
            cout << "未找到 tasks.csv，将以空任务列表启动。首次保存时会创建文件。\n";
            return;
        }
        tasks.clear();
        string line;
        while (getline(in, line)) {
            if (line.empty()) continue;
            stringstream ss(line);
            Task t; string done;
            if (getline(ss, line, ',')) {
                try { t.id = stoi(line); } catch (...) { continue; }
            } else continue;
            string minutesText, importanceText;
            if (!getline(ss, t.course, ',') || !getline(ss, t.title, ',') ||
                !getline(ss, t.deadline, ',') || !getline(ss, minutesText, ',') ||
                !getline(ss, importanceText, ',') || !getline(ss, done)) continue;
            try { t.minutes = stoi(minutesText); t.importance = stoi(importanceText); }
            catch (...) { continue; }
            t.done = (done == "1");
            if (!validDate(t.deadline) || t.minutes <= 0 || t.importance < 1 || t.importance > 5) continue;
            tasks.push_back(t);
            nextId = max(nextId, t.id + 1);
        }
        cout << "已加载 " << tasks.size() << " 条任务。\n";
    }

    void save() const {
        ofstream out(dataFile);
        if (!out) { cout << "保存失败：无法写入 tasks.csv。\n"; return; }
        for (const auto& t : tasks)
            out << t.id << ',' << t.course << ',' << t.title << ',' << t.deadline << ','
                << t.minutes << ',' << t.importance << ',' << (t.done ? 1 : 0) << '\n';
        cout << "数据已保存到 tasks.csv。\n";
    }

    void list(const vector<Task>& data) const {
        if (data.empty()) { cout << "没有符合条件的任务。\n"; return; }
        cout << left << setw(5) << "编号" << setw(14) << "课程" << setw(25) << "任务"
             << setw(13) << "截止日期" << setw(9) << "分钟" << setw(8) << "重要度" << "状态\n";
        for (const auto& t : data) printTask(t);
    }

    void add() {
        Task t; t.id = nextId;
        if (!readText("课程名称：", t.course) || !readText("任务名称：", t.title)) return;
        cout << "截止日期（YYYY-MM-DD）：";
        getline(cin, t.deadline);
        if (!validDate(t.deadline)) { cout << "日期格式或日期值无效。\n"; return; }
        if (!readInt("预计用时（分钟，1~10000）：", 1, 10000, t.minutes) ||
            !readInt("重要程度（1~5，5最高）：", 1, 5, t.importance)) return;
        tasks.push_back(t); ++nextId;
        cout << "任务添加成功。\n";
    }

    void edit() {
        int id;
        if (!readInt("输入要修改的任务编号：", 1, 100000000, id)) return;
        for (auto& t : tasks) if (t.id == id) {
            string s;
            cout << "新课程名称（直接回车保持不变）："; getline(cin, s);
            if (!trim(s).empty() && s.find(',') == string::npos) t.course = trim(s);
            cout << "新任务名称（直接回车保持不变）："; getline(cin, s);
            if (!trim(s).empty() && s.find(',') == string::npos) t.title = trim(s);
            cout << "新截止日期（YYYY-MM-DD，直接回车保持不变）："; getline(cin, s);
            if (!trim(s).empty()) {
                if (!validDate(trim(s))) { cout << "日期无效，本次日期不修改。\n"; }
                else t.deadline = trim(s);
            }
            int x;
            if (readInt("新预计用时（分钟，1~10000）：", 1, 10000, x)) t.minutes = x;
            if (readInt("新重要程度（1~5）：", 1, 5, x)) t.importance = x;
            cout << "任务修改完成。\n"; return;
        }
        cout << "未找到该编号。\n";
    }

    void removeTask() {
        int id;
        if (!readInt("输入要删除的任务编号：", 1, 100000000, id)) return;
        auto it = find_if(tasks.begin(), tasks.end(), [id](const Task& t){ return t.id == id; });
        if (it == tasks.end()) { cout << "未找到该编号。\n"; return; }
        tasks.erase(it); cout << "删除成功。\n";
    }

    void markDone() {
        int id;
        if (!readInt("输入任务编号：", 1, 100000000, id)) return;
        for (auto& t : tasks) if (t.id == id) {
            t.done = true; cout << "已标记为完成。\n"; return;
        }
        cout << "未找到该编号。\n";
    }

    void query() const {
        string today;
        cout << "输入今天日期（YYYY-MM-DD）："; getline(cin, today);
        if (!validDate(today)) { cout << "日期无效。\n"; return; }
        vector<Task> result;
        for (const auto& t : tasks) if (!t.done && t.deadline < today) result.push_back(t);
        cout << "\n逾期未完成任务：\n"; list(result);
        result.clear();
        for (const auto& t : tasks) if (!t.done) result.push_back(t);
        cout << "\n全部未完成任务：\n"; list(result);
    }

    void schedule() const {
        string today;
        cout << "输入今天日期（YYYY-MM-DD）："; getline(cin, today);
        if (!validDate(today)) { cout << "日期无效。\n"; return; }
        int available;
        if (!readInt("今天可用学习时间（分钟，1~1440）：", 1, 1440, available)) return;
        vector<Task> candidates;
        for (const auto& t : tasks) if (!t.done) candidates.push_back(t);
        stable_sort(candidates.begin(), candidates.end(), [&](const Task& a, const Task& b) {
            int pa = priority(a, today), pb = priority(b, today);
            if (pa != pb) return pa > pb;
            if (a.deadline != b.deadline) return a.deadline < b.deadline;
            return a.id < b.id;
        });

        ofstream out("schedule.txt");
        if (!out) { cout << "无法写入 schedule.txt。\n"; return; }
        int used = 0;
        out << "学习任务安排结果\n日期：" << today << "\n可用时间：" << available << " 分钟\n\n";
        cout << "\n今日安排（按优先级依次放入）：\n";
        for (const auto& t : candidates) {
            if (used + t.minutes <= available) {
                cout << "[安排] " << t.title << "（" << t.minutes << "分钟，优先级分 "
                     << priority(t,today) << "）\n";
                out << "[安排] " << t.course << " - " << t.title << "，" << t.minutes
                    << "分钟，截止 " << t.deadline << "，优先级分 " << priority(t,today) << "\n";
                used += t.minutes;
            } else {
                cout << "[未安排] " << t.title << "（需要 " << t.minutes
                     << " 分钟，剩余 " << available-used << " 分钟）\n";
                out << "[未安排] " << t.course << " - " << t.title << "，需要 "
                    << t.minutes << "分钟；原因：剩余时间不足。\n";
            }
        }
        cout << "总安排时间：" << used << "/" << available << " 分钟。\n";
        out << "\n总安排时间：" << used << "/" << available << " 分钟。\n";
        cout << "安排结果已保存到 schedule.txt。\n";
    }

    void run() {
        load();
        while (true) {
            cout << "\n========== 学习任务安排系统 ==========\n"
                 << "1. 查看全部任务\n2. 添加任务\n3. 修改任务\n4. 删除任务\n"
                 << "5. 标记任务完成\n6. 查询未完成/逾期任务\n7. 生成今日安排\n"
                 << "8. 保存数据\n0. 保存并退出\n请选择：";
            string choice; if (!getline(cin, choice)) break;
            if (choice == "1") list(tasks);
            else if (choice == "2") add();
            else if (choice == "3") edit();
            else if (choice == "4") removeTask();
            else if (choice == "5") markDone();
            else if (choice == "6") query();
            else if (choice == "7") schedule();
            else if (choice == "8") save();
            else if (choice == "0") { save(); cout << "程序结束。\n"; break; }
            else cout << "菜单选项无效，请重新输入。\n";
        }
    }
};

int main() {
    ios::sync_with_stdio(false);
    
    TaskManager app;
    app.run();
    return 0;
}
