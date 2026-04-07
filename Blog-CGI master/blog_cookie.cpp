#include <iostream>
#include <cgicc/Cgicc.h>
#include <cgicc/HTTPHTMLHeader.h>
#include <cgicc/HTTPRedirectHeader.h>
#include <cgicc/HTTPCookie.h>
#include <vector>
#include "db.hpp"

using namespace cgicc;

int main(){
    Cgicc cgi;

    // Retrieve session ID from cookie empty = not logged in
    std::string session = getSessionID(cgi);

    // Retrieve the currently logged in user’s ID
    int user_id = getUserID(cgi);

    // Connect to the database
    auto conn = db_connect();

    // If session is invalid stop rendering page
    if (session.empty()) {
        return 0;
    }

    // Output the HTML header
    std::cout << HTTPHTMLHeader() << std::endl;

    // Begin static HTML structure (top bar, layout, sidebar)
    std::cout <<  R"(
<!DOCTYPE html>
<html>
<head>
    <title>Blog Page</title>
    <link rel="stylesheet" href="/blog.css">
</head>
<body>
<div class="topbar">
    <h1>Blog - Post something?</h1>
</div>
<div class="container">

    <div class="sidebar">
        <a href="/cgi-bin/logout.cgi">Logout</a>
        <a href="/cgi-bin/account.cgi">Account</a>
        <a href="/register-page.html">Admin</a>
    </div>

    <div class="main">
        <div class="messages">
    )";

    // Fetch posts from database: post_id, author id, content, timestamp
    auto posts = db_select(conn.get(),
        "SELECT post_id, id, content, created "
        "FROM blog.posts "
        "ORDER BY created DESC"
    );

    // Loop through each post returned by the query
    while (posts->next()) {
        auto post_id = posts->getInt("post_id"); // ID of this post
        auto id      = posts->getInt("id");      // User ID of who posted it

        // Translate user ID to username with helper function
        std::string name = idToUser(conn.get(), id);

        // Query total vote score for this post: SUM(+1 / -1)
        auto scoreQuery = db_select(conn.get(),
            "SELECT COALESCE(SUM(vote), 0) AS score "
            "FROM blog.votes WHERE post_id=" + std::to_string(post_id)
        );

        int score = 0;
        if (scoreQuery->next()) {
            score = scoreQuery->getInt("score");
        }

        // Begin rendering a post block
        std::cout << "<div class='post'>\n";

        // Voting buttons container
        std::cout << "<div class='votes'>\n";

        // Upvote button posts to vote.cgi with vote=up
        std::cout << "<form action='/cgi-bin/vote.cgi' method='POST' style='display:inline;'>\n";
        std::cout << "<input type='hidden' name='post_id' value='" << post_id << "'>\n";
        std::cout << "<input type='hidden' name='vote' value='up'>\n";
        std::cout << "<button type='submit'>&#8593</button>\n";
        std::cout << "</form>\n";

        // Display current score
        std::cout << "<span style='margin:0 10px;'>" << score << "</span>\n";

        // Downvote button
        std::cout << "<form action='/cgi-bin/vote.cgi' method='POST' style='display:inline;'>\n";
        std::cout << "<input type='hidden' name='post_id' value='" << post_id << "'>\n";
        std::cout << "<input type='hidden' name='vote' value='down'>\n";
        std::cout << "<button type='submit'>&#8595</button>\n";
        std::cout << "</form>\n";

        std::cout << "</div>\n"; 

        // If the post belongs to the logged-in user show an Edit button
        if (id == user_id) {
            std::cout << "<form action='/cgi-bin/editpost.cgi' method='GET' style='display:inline;'>\n";
            std::cout << "<input type='hidden' name='post_id' value='" << post_id << "'>\n";
            std::cout << "<button type='submit'>Edit</button>\n";
            std::cout << "</form>\n";
        }

        // Display post author, content and timestamp
        std::cout << "<strong>" << name << "</strong><br>\n";
        std::cout << "<p>" << posts->getString("content") << "</p>\n";
        std::cout << "<small>" << posts->getString("created") << "</small>\n";

        std::cout << "</div>\n"; // end post block
    }

    // Close messages div and show "New Post" form
    std::cout << R"( </div>

        <form class="newpost" method="POST" action="/cgi-bin/post.cgi">
            <textarea name="post" placeholder="Write message here"></textarea>
            <button type="submit">Submit</button>
        </form>
    </div>

</div>

</body>
</html>
)";

    return 0;
}
