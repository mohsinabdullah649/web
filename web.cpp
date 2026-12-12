#include <iostream>
#include <string>
#include <cstdlib>

#ifdef _WIN32
#include <winsock2.h>
#pragma comment(lib, "ws2_32.lib")
#else
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
typedef int SOCKET;
#define INVALID_SOCKET -1
#define closesocket close
#endif
using namespace std;

struct Book { string name; int price; };

const Book books[10] = {
    { "C++ Programming", 900 },{ "Data Structures", 850 },
    { "Computer Networks", 1100 },{ "Operating Systems", 1200 },
    { "Database Systems", 1000 },{ "Software Engineering", 950 },
    { "Artificial Intelligence", 1300 },{ "Web Development", 800 },
    { "Discrete Mathematics", 750 },{ "Technical Writing", 600 }
};

string page(const string& body) {
    return "<!DOCTYPE html><html><head><meta charset='utf-8'>"
        "<meta name='viewport' content='width=device-width, initial-scale=1'>"
        "<title>Book Store</title><style>"
        "body{font-family:Arial,sans-serif;max-width:600px;margin:30px auto;padding:0 15px}"
        "table{width:100%;border-collapse:collapse}"
        "th,td{border:1px solid #ccc;padding:8px;text-align:left}"
        "th{background:#1f4e79;color:#fff}"
        "button{margin-top:15px;padding:10px 25px;cursor:pointer}"
        "</style></head><body>" + body + "</body></html>";
}

string homePage() {
    string s = "<h1>Book Store</h1><form method='POST' action='/buy'>"
        "<table><tr><th>Select</th><th>Book</th><th>Price (Rs)</th></tr>";
    for (int i = 0; i < 10; i++) {
        s += "<tr><td><input type='checkbox' name='b" + to_string(i) + "'></td><td>"
            + books[i].name + "</td><td>" + to_string(books[i].price) + "</td></tr>";
    }
    s += "</table><button type='submit'>Buy selected books</button></form>";
    return page(s);
}

string buyPage(const string& data) {   // data looks like: b0=on&b3=on
    string form = "&" + data;
    string list;
    int total = 0;
    for (int i = 0; i < 10; i++) {
        if (form.find("&b" + to_string(i) + "=") != string::npos) {
            list += "<li>" + books[i].name + " - Rs " + to_string(books[i].price) + "</li>";
            total += books[i].price;
        }
    }
    if (total == 0)
        return page("<h2>No book selected</h2><a href='/'>Go back and select a book</a>");
    return page("<h2>Thank you for your order!</h2><ul>" + list + "</ul><h3>Total: Rs "
        + to_string(total) + "</h3><a href='/'>Buy more books</a>");
}

// Read the full request (headers + form data)
string readRequest(SOCKET client) {
    string req;
    char buf[2048];
    while (req.size() < 16384) {
        int n = recv(client, buf, sizeof(buf), 0);
        if (n <= 0) break;
        req.append(buf, n);
        size_t end = req.find("\r\n\r\n");
        if (end == string::npos) continue;
        size_t p = req.find("Content-Length:");
        size_t len = (p == string::npos) ? 0 : atoi(req.c_str() + p + 15);
        if (req.size() >= end + 4 + len) break;
    }
    return req;
}

int main() {
#ifdef _WIN32
    WSADATA wsa;
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) return 1;
#endif
    SOCKET server = socket(AF_INET, SOCK_STREAM, 0);
    sockaddr_in addr = {};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = inet_addr("127.0.0.1");
    addr.sin_port = htons(8080);

    if (server == INVALID_SOCKET || bind(server, (sockaddr*)&addr, sizeof(addr)) != 0
        || listen(server, 10) != 0) {
        cout << "Could not start server. Is port 8080 already in use?\n";
        return 1;
    }
    cout << "Server running. Open http://localhost:8080\n";

    while (true) {
        SOCKET client = accept(server, nullptr, nullptr);
        if (client == INVALID_SOCKET) continue;

        // Don't let an idle browser connection block the server
#ifdef _WIN32
        DWORD timeout = 2000;
#else
        timeval timeout = { 2, 0 };
#endif
        setsockopt(client, SOL_SOCKET, SO_RCVTIMEO, (const char*)&timeout, sizeof(timeout));

        string req = readRequest(client);
        if (!req.empty()) {
            size_t end = req.find("\r\n\r\n");
            string html = (req.rfind("POST /buy", 0) == 0 && end != string::npos)
                ? buyPage(req.substr(end + 4))
                : homePage();
            string res = "HTTP/1.1 200 OK\r\nContent-Type: text/html; charset=utf-8\r\n"
                "Content-Length: " + to_string(html.size()) +
                "\r\nConnection: close\r\n\r\n" + html;
            send(client, res.c_str(), (int)res.size(), 0);
        }
        closesocket(client);
    }
}
