#include <iostream>
#include <cgicc/Cgicc.h>
#include <cgicc/HTTPHTMLHeader.h>
#include <cgicc/HTTPRedirectHeader.h>
#include <cgicc/HTTPCookie.h>
#include "db.hpp"
#include <stdio.h>
#include <unistd.h>
#include <fcntl.h>
#include <sstream>
#include <fstream>

using namespace cgicc;

/*
 * sessionID()
 * Generates a secure 16-byte random session token using /dev/urandom.
 * Converts it into a hex string suitable for cookie storage.
 */
std::string sessionID() {
    unsigned char sessionid[16];

    int fd = open("/dev/urandom", O_RDONLY);
    read(fd, sessionid, 16);
    close(fd);

    std::stringstream rand_stream;
    for (int i = 0; i < 16; ++i)
        rand_stream << std::hex << (int)sessionid[i];

    return rand_stream.str();
}

int main() {
    Cgicc cgi;

    // Read the username and 2FA code submitted from twofactor.html
    std::string username = cgi("username");
    std::string code = cgi("code");

    // Connect to the database
    auto conn = db_connect();

    /*
     * Retrieve the user ID belonging to the submitted username.
     * If not found, redirect back to 2FA page.
     */
    std::string id =
        "SELECT id FROM blog.users WHERE user='" + username + "'";

    auto id_query = db_select(conn.get(), id);

    if (!id_query->next()) {
        std::cout << HTTPRedirectHeader("/twofactor.html") << std::endl;
        return 0;
    }

    int user_id = id_query->getInt("id");

    /*
     * Verify the 2FA code.
     * Must match:
     * - the correct user_id
     * - the code string
     * - within the expiry window (expires > NOW())
     */
    std::string q =
        "SELECT * FROM blog.twofa WHERE id='" + std::to_string(user_id) +
        "' AND code='" + code + "' AND expires > NOW()";

    auto res = db_select(conn.get(), q);

    // If valid create a session cookie & store session in DB
    if (res->next()) {

        // Invalidate the used 2FA code
        db_execute(conn.get(),
            "DELETE FROM blog.twofa WHERE id='" + std::to_string(user_id) + "'"
        );

        // Generate a new session token
        std::string s = sessionID();

        // Store the session server-side in the cookies table
        std::string sess_query =
            "INSERT INTO blog.cookies (session_id, id, expires) "
            "VALUES ('" + s + "', '" + std::to_string(user_id) + "', "
            "NOW() + INTERVAL 1 HOUR)";

        db_execute(conn.get(), sess_query);

        // Send cookie to browser
        HTTPCookie cookie("Session-ID", s);
        cookie.setPath("/");
        cookie.setMaxAge(3600); // 1 hour

        // Redirect user into the authenticated blog page
        std::cout << "Status: 302 Found\r\n";
        std::cout << cookie << "\r\n";
        std::cout << "Location: /cgi-bin/blog.cgi\r\n\r\n";
        return 0;
    }
    else {
        // Invalid or expired code return to 2FA page
        std::cout << HTTPRedirectHeader("/twofactor.html") << std::endl;
        return 0;
    }
}
