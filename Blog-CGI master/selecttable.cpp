// Includes
#include <iostream>
#include <mariadb/conncpp.hpp>
#include <stdio.h>
#include <cgicc/HTTPHTMLHeader.h>
#include <cgicc/Cgicc.h>

// Function to print Contacts
void printContacts(std::shared_ptr<sql::Statement> &stmnt)
{
   try {
       
      // Execute SELECT Statement
      std::unique_ptr<sql::ResultSet> res(
            stmnt->executeQuery("SELECT id,user, password, email, user_group FROM blog.users")
         );
      std::cout << "<html><head><title>User Table</title></head><body>\n";
      std::cout << "<h2>User Data</h2>\n";

        
      std::cout << "<table border='1' cellpadding='5' cellspacing='0'>\n";
      std::cout << "<tr><th>ID</th><th>user</th><th>password</th><th>email</th><th>user group</th></tr>\n";

      while (res->next()) {
            std::cout << "<tr>";
            std::cout << "<td>" << res->getInt("id") << "</td>";
            std::cout << "<td>" << res->getString("user") << "</td>";
            std::cout << "<td>" << res->getString("password") << "</td>";
            std::cout << "<td>" << res->getString("email") << "</td>";
            std::cout << "<td>" << res->getString("user_group") << "</td>";
            std::cout << "</tr>\n";
        }

        std::cout << "</table>\n</body></html>";
        
      // Loop over Result-set
      
   }

   // Catch Exception
   catch (sql::SQLException& e) {
      std::cerr << "Error printing contacts: "
         << e.what() << std::endl;
   }
}

// Main Process
int main(int argc, char **argv)
{
   std::cout << cgicc::HTTPHTMLHeader() << std::endl;
   std::cout << "Blog Site" << std::endl;
   try {
      // Instantiate Driver
      sql::Driver* driver = sql::mariadb::get_driver_instance();

      // Configure Connection
      // The URL or TCP connection string format is
      // ``jdbc:mariadb://host:port/database``.
      sql::SQLString url("jdbc:mariadb://localhost/blog");

      // Use a properties map for the other connection options
      sql::Properties properties({
            {"user", "blog_admin"},
            {"password", "blog_pass"},
         });

    // Establish Connection
      // Use a smart pointer for extra safety
      std::unique_ptr<sql::Connection> conn(driver->connect(url, properties));

      // Create a Statement
      // Use a smart pointer for extra safety
      std::shared_ptr<sql::Statement> stmnt(conn->createStatement());

      printContacts(stmnt);

      // Close Connection
      conn->close();
   }

   // Catch Exceptions
   catch (sql::SQLException &e) {
      std::cerr << "Error Connecting to the database: "
         << e.what() << std::endl;

      // Exit (Failed)
      return 1;
   }

    
   
    
    
   // Exit (Success)
   return 0;
}
