#include <iostream>
#include <cgicc/Cgicc.h>
#include <cgicc/HTTPRedirectHeader.h>
#include "db.hpp"

using namespace cgicc;

int main() {
    Cgicc cgi;

    // Get the session ID which ensures user is logged in
    std::string sess = getSessionID(cgi);

    // Get the user ID associated with this session
    int user_id = getUserID(cgi);

    // Connect to the database
    auto conn = db_connect();

    // Extract post_id and content from the request 
    int post_id = std::stoi(cgi("post_id"));
    std::string content = cgi("content");

    // Retrieve the post from the database and confirm ownership
    auto owner = db_select(conn.get(),
        "SELECT id,content FROM blog.posts WHERE post_id=" + std::to_string(post_id)
    );

    // If the post does not exist OR the logged-in user is not the owner deny access
    if (!owner->next() || owner->getInt("id") != user_id) {
        std::cout << HTTPRedirectHeader("/cgi-bin/blog.cgi") << std::endl;
        return 0;
    }

    // If the request is GET display the edit form
    if (cgi.getEnvironment().getRequestMethod() == "GET") {
        // Retrieve the existing content so the user can edit it
        std::string old_content = owner->getString("content").c_str();

        // Output HTML headers
        std::cout << "Content-Type: text/html\r\n\r\n";

        // Render the edit form pre-filled with the post's current content
        std::cout << "<html><body>";
        std::cout << "<h2>Edit Post</h2>";
        std::cout << "<form action='/cgi-bin/editpost.cgi' method='POST'>";

        // Hidden field tells the post handler which post to update
        std::cout << "<input type='hidden' name='post_id' value='" << post_id << "'>";

        // Textarea containing old content for editing
        std::cout << "<textarea name='content' rows='10' cols='60'>";
        std::cout << old_content;
        std::cout << "</textarea><br><br>";

        // Submit button
        std::cout << "<button type='submit'>Save Changes</button>";
        std::cout << "</form>";
        std::cout << "</body></html>";

        return 0;
    }

    // If request is POST update the post content in the database
    std::string q =
        "UPDATE blog.posts SET content='" + content +
        "' WHERE post_id=" + std::to_string(post_id);

    db_execute(conn.get(), q);

    // Redirect the user back to the blog page after saving changes
    std::cout << "Status: 302 Found\r\n";
    std::cout << "Location: /cgi-bin/blog.cgi\r\n\r\n";
}
