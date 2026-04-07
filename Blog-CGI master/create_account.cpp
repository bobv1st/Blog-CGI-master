#include <iostream>
#include <cgicc/Cgicc.h>                
#include <cgicc/HTTPHTMLHeader.h>       
#include "db.hpp"                       -
#include <cgicc/HTTPRedirectHeader.h>   
#include "bcrypt/BCrypt.hpp"            
using namespace cgicc;

int main() {
    Cgicc cgi;

    // Retrieve the ID of the currently logged-in user using the session cookie.
    // If the user is not logged in this returns 0 
    int user_id = getUserID(cgi);

    // Read the form fields submitted from the "Create Account" page
    std::string username = cgi("username");
    std::string password = cgi("password");
    std::string email    = cgi("email");

    // Hash the password using bcrypt before storing it in the database
    std::string hash = BCrypt::generateHash(password);

    // Connect to the database
    auto conn = db_connect();
    if (!conn) {
        // If DB connection fails output an error 
        std::cout << "<h2>Database connection failed</h2>";
        return 0;
    }

    /*
     * Before creating a new account ensure the current user is an admin
     * The user_group field in blog.users determines permissions.
     */
    std::string user_q =
        "SELECT user_group FROM blog.users WHERE id =" + std::to_string(user_id);

    auto query = db_select(conn.get(), user_q);

    // If no row is returned OR the user is not an admin deny access
    if (!query->next() || query->getString("user_group") != "admin") {
        // Redirect unauthorized users back to the blog page
        std::cout << HTTPRedirectHeader("/cgi-bin/blog.cgi") << std::endl;
        return 0;
    }

    /*
     * Insert the new user into the database.
     * Uses the hashed password
     */
    std::string q =
        "INSERT INTO blog.users (user,password,email) VALUES ('" +
        username + "','" + hash + "','" + email + "')";

    // Execute the insert query
    auto res = db_execute(conn.get(), q);

    // If successful redirect back to the blog
    if (res) {
        std::cout << "Location: /cgi-bin/blog.cgi\r\n\r\n";
        return 0;
    } else {
        // If insertion fails redirect back to the account creation form
        std::cout << HTTPRedirectHeader("/create-account.html");
        return 0;
    }

    return 0;
}
