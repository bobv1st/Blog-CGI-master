#include <iostream>
#include <cgicc/Cgicc.h>                
#include <cgicc/HTTPHTMLHeader.h>       
#include <cgicc/HTTPRedirectHeader.h>   
#include <cgicc/HTTPCookie.h>          
#include <bcrypt/BCrypt.hpp>            
#include "db.hpp"                       
#include <stdio.h>
#include <unistd.h>
#include <fcntl.h>
#include <sstream>
#include <fstream>

using namespace cgicc;

/*
 * sendEmail()
 * Simulates sending an email by writing to a local spool file.
 */
void sendEmail(const std::string& to,
               const std::string& subject,
               const std::string& body)
{
    std::ofstream spool("mailspool.txt", std::ios::app);
    spool << "-----------------------------\n";
    spool << "To: " << to << "\n";
    spool << "Subject: " << subject << "\n";
    spool << "Message: " << body << "\n";
    spool << "-----------------------------\n\n";
    spool.close();
}

/*
 * twoFactor()
 * Generates a short 2FA code using 3 bytes from /dev/urandom.
 * The bytes are converted into a hex string (e.g., "a13ff2").
 */
std::string twoFactor() {
    unsigned char sessionid[3];

    // Read 3 random bytes
    int fd = open("/dev/urandom", O_RDONLY);
    read(fd, sessionid, 3);
    close(fd);

    // Convert bytes into hex string
    std::stringstream rand_stream;
    for (int i = 0; i < 3; ++i)
        rand_stream << std::hex << (int)sessionid[i];

    return rand_stream.str();
}

int main() {
    Cgicc cgi;

    // Extract form fields from POST data
    std::string username = cgi("username");
    std::string password = cgi("password");

    // Open database connection
    auto conn = db_connect();
    if (!conn) {
        // If DB connection fails, redirect back to login
        std::cout << HTTPRedirectHeader("/login-page.html");
        return 0;
    }

    // Query the database for the user by username
    std::string q =
        "SELECT id, password, email FROM blog.users WHERE user='" + username + "'";

    auto res = db_select(conn.get(), q);

    // If a matching user was found
    if (res->next()) {
        int user_id = res->getInt("id");
        std::string stored = res->getString("password").c_str(); // Hashed password
        std::string email  = res->getString("email").c_str();

        // Validate the provided password against the stored bcrypt hash
        if (BCrypt::validatePassword(password, stored)) {

            // Generate a one-time 2FA code
            std::string code = twoFactor();

            // Store the code in the twofa table with a 5-minute expiry
            std::string q2 =
                "INSERT INTO blog.twofa (id, code, expires) VALUES (" +
                std::to_string(user_id) + ", '" + code + "', NOW() + INTERVAL 5 MINUTE)";

            db_execute(conn.get(), q2);

            // Simulate emailing the user their 2FA code
            sendEmail(email, "Your 2FA Login Code",
                      "Your two-factor authentication code is: " + code);

            // Redirect user to 2FA input page
            std::cout << HTTPRedirectHeader("/twofactor.html") << std::endl;
            return 0;
        }
    }

    // If login fails, redirect back to login page
    std::cout << HTTPRedirectHeader("/login-page.html") << std::endl;
    return 0;
}
