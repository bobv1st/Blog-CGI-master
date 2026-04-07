#include <iostream>
#include <cgicc/Cgicc.h>
#include <cgicc/HTTPCookie.h>
#include <cgicc/HTTPRedirectHeader.h>
#include "db.hpp"

using namespace cgicc;

int main() {
    Cgicc cgi;

    // Retrieve the session ID from the user's cookies.
    // If the cookie is missing or invalid session will be empty.
    std::string sess = getSessionID(cgi);

    // Connect to the database
    auto conn = db_connect();

    /*
     * Check whether the session exists in the database and is not expired.
     * Only valid logged in users are allowed to create posts.
     */
    std::string q =
        "SELECT id FROM blog.cookies "
        "WHERE session_id='" + sess + "' AND expires > NOW()";

    auto rs = db_select(conn.get(), q);

    // If session is not valid redirect the user to login
    if (!rs->next()) {
        std::cout << HTTPRedirectHeader("/login.html") << std::endl;
        return 0;
    }

    // The user ID associated with this session
    int user_id = rs->getInt("id");

    // Read the posted text from the form
    std::string content = cgi("post");

    // Prevent inserting empty posts
    if (content.empty()) {
        std::cout << HTTPRedirectHeader("/cgi-bin/blog.cgi") << std::endl;
        return 0;
    }

    /*
     * Insert the new post into the database.
     * id = the user creating the post
     * content = the text of the post
     * created = current timestamp
     */
    std::string insert =
        "INSERT INTO blog.posts (id, content, created) VALUES ("
        "'" + std::to_string(user_id) + "', '" + content + "', NOW())";

    db_execute(conn.get(), insert);

    // Redirect the user back to the blog page after posting
    std::cout << "Status: 302 Found\r\n";
    std::cout << "Location: /cgi-bin/blog.cgi\r\n\r\n";
    return 0;
}

