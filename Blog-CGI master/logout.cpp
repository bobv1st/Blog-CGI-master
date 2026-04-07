#include <iostream>
#include <cgicc/Cgicc.h>
#include <cgicc/HTTPCookie.h>
#include "db.hpp"

using namespace cgicc;

int main() {
    Cgicc cgi;

    // Connect to the database so we can remove the stored session entry
    auto conn = db_connect();

    // Retrieve all cookies sent by the client
    const std::vector<cgicc::HTTPCookie>& cookies =
        cgi.getEnvironment().getCookieList();

    /*
     * Loop through cookies to find the "Session-ID".
     * Remove its entry from the blog.cookies table
     */
    if (!cookies.empty()) {
        for (const cgicc::HTTPCookie& c : cookies) {

            // Find session ID cookie
            if (c.getName() == "Session-ID") {

                // Delete session on the server side
                std::string q =
                    "DELETE FROM blog.cookies WHERE session_id='" +
                    c.getValue() + "'";

                db_execute(conn.get(), q);
            }
        }
    }

    /*
     * Now overwrite the browser cookie:
     * Set value to empty string
     * Set max age to 0 to instruct browser to delete the cookie immediately
     */
    HTTPCookie cookie("Session-ID", "");
    cookie.setPath("/");
    cookie.setMaxAge(0);

    // Redirect user back to the login page after logout
    std::cout << "Status: 302 Found\r\n";
    std::cout << cookie << "\r\n";        // Sends deletion cookie
    std::cout << "Location: /login.html\r\n\r\n";

    return 0;
}
