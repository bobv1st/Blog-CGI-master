#include <iostream>
#include <cgicc/Cgicc.h>
#include "db.hpp"

using namespace cgicc;

int main() {
    Cgicc cgi;


    std::string sess = getSessionID(cgi);
    auto conn = db_connect();

  
    std::string q =
        "SELECT id FROM blog.cookies "
        "WHERE session_id='" + sess + "' AND expires > NOW()";

    auto rs = db_select(conn.get(), q);
    if (!rs->next()) {
        std::cout << "Status: 302 Found\r\n";
        std::cout << "Location: /login-page.html\r\n\r\n";
        return 0;
    }

    int user_id = rs->getInt("id");

 
    int post_id = std::stoi(cgi("post_id"));
    std::string voteType = cgi("vote");

    
    int value;
    if (voteType == "up") {
        value = 1;
    } else {
        value = -1;
    }



    std::string voteSQL =
        "INSERT INTO blog.votes (post_id, id, vote) "
        "VALUES (" + std::to_string(post_id) + ", " +
                      std::to_string(user_id) + ", " +
                      std::to_string(value) + ") "
        "ON DUPLICATE KEY UPDATE vote=" + std::to_string(value);

    db_execute(conn.get(), voteSQL);


    std::cout << "Status: 302 Found\r\n";
    std::cout << "Location: /cgi-bin/blog.cgi\r\n\r\n";
}
