/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   LocationConfig.hpp                                 :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: akonstan <akonstan@student.42warsaw.pl>    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/22 18:17:02 by akonstan          #+#    #+#             */
/*   Updated: 2026/12/30 17:09:02 by akonstan         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#ifndef LOCATIONCONFIG_HPP
# define LOCATIONCONFIG_HPP

#include <string>
#include <vector> 

// location /path {...} 
struct LocationConfig
{   
	std::string					path; // "/"  "/cgi-bin"
	std::string 				root;
	std::string 				index;
	std::vector<std::string>	allowedMethods; // get post delete
	bool						autoindex; // default false;
	std::string					uploadStore;
	std::string					cgiExt; // .py
	std::string					cgiPass; // /usr/bin/python3
	int							redirectCode;
	std::string					redirectUrl;

	LocationConfig();

};
#endif
