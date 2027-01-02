<?php
// Second CGI type: run by php-cgi, see cgi_ext / cgi_pass in the config file
$name = isset($_GET["name"]) ? $_GET["name"] : "world";
echo "<h1>Hello " . htmlspecialchars($name) . " from PHP</h1>\n";
echo "<p>Method: " . $_SERVER["REQUEST_METHOD"] . "</p>\n";
echo "<p>Session cookie received: " . (isset($_COOKIE["session_id"]) ? "yes" : "no") . "</p>\n";
