#ifndef DB_HPP
#define DB_HPP


#include <mariadb/conncpp.hpp>
#include <memory>
#include <string>
#include <iostream>
#include <cgicc/Cgicc.h>
#include <cgicc/HTTPRedirectHeader.h>
#include <cgicc/HTTPCookie.h>
#include <vector>


int getUserID(const cgicc::Cgicc& cgi);

std::string idToUser(sql::Connection* conn, int user_id);

std::unique_ptr<sql::Connection> db_connect();

std::unique_ptr<sql::ResultSet> db_select(
    sql::Connection* conn,
    const std::string& query
);


int db_execute(
    sql::Connection* conn,
    const std::string& query
);

std::string db_sanitise(const std::string& input);

std::string getSessionID(const cgicc::Cgicc& cgi); 

#endif
