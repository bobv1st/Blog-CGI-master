#include "db.hpp"
#include <cgicc/Cgicc.h>
using namespace cgicc;


std::unique_ptr<sql::Connection> db_connect() {
    try {
        
        sql::Driver* driver = sql::mariadb::get_driver_instance();
        
        sql::SQLString url("jdbc:mariadb://localhost/blog");

    
      sql::Properties properties({
            {"user", "blog_admin"},
            {"password", "blog_pass"},
         });


        return std::unique_ptr<sql::Connection>(
    driver->connect(url, properties)
);

    } catch (sql::SQLException& e) {
        std::cerr << "DB connection error: " << e.what() << std::endl;
        return nullptr;
    }
}

std::unique_ptr<sql::ResultSet> db_select(
    sql::Connection* conn,
    const std::string& query
) {
    std::unique_ptr<sql::Statement> stmt(conn->createStatement());
    return std::unique_ptr<sql::ResultSet>(stmt->executeQuery(query));
}

int db_execute(
    sql::Connection* conn,
    const std::string& query
) {
    std::unique_ptr<sql::Statement> stmt(conn->createStatement());
    return stmt->executeUpdate(query);
}

std::string getSessionID(const Cgicc& cgi) {
    
    
   
   
   
    const std::vector<cgicc::HTTPCookie>& cookies =
        cgi.getEnvironment().getCookieList();
    

    if (cookies.empty()) {
        
        std::cout << HTTPRedirectHeader("/login-page.html");
        return "";
    }
    else
    {
        
            for (const cgicc::HTTPCookie& c : cookies) {
                if (c.getName() == ("Session-ID")) {
                    auto conn = db_connect();

                    std::string q = "SELECT session_id FROM blog.cookies WHERE session_id='" + c.getValue() + "'";

                    auto res = db_select(conn.get(), q);

                    if (res->next()) {
                        return c.getValue();
                    }
                    else{
                        std::cout << HTTPRedirectHeader("/login-page.html");
                        return "";
                    }
                        
                    
                   
                    
                    
                }
                
            }

            std::cout << HTTPRedirectHeader("/login-page.html");
            return "";
        }
        
        
}

int getUserID(const Cgicc& cgi) {
    
    
   
   
   
    const std::vector<cgicc::HTTPCookie>& cookies =
        cgi.getEnvironment().getCookieList();
    

    if (cookies.empty()) {
        
        std::cout << HTTPRedirectHeader("/login-page.html");
        return 0;
    }
    else
    {
        
            for (const cgicc::HTTPCookie& c : cookies) {
                if (c.getName() == ("Session-ID")) {
                    auto conn = db_connect();

                    std::string q = "SELECT id FROM blog.cookies WHERE session_id='" + c.getValue() + "'";

                    auto res = db_select(conn.get(), q);

                    if (res->next()) {
                        
                        return res->getInt("id");
                    }
                    else{
                        std::cout << HTTPRedirectHeader("/login-page.html");
                        return 0;
                    }
                        
                    
                    
                }
                
            }

            std::cout << HTTPRedirectHeader("/login-page.html");
            return 0;
        }
        
        
}


std::string idToUser(sql::Connection* conn, int user_id) {
    
    std::string q =
        "SELECT user FROM blog.users WHERE id='" +
        std::to_string(user_id) + "'";

    auto res = db_select(conn, q);

    if (res->next()) {
        return res->getString("user").c_str();
    }

    // Not found
    return "";
}
