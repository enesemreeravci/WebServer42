/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   HttpRequestTarget.hpp                              :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: akonstan <akonstan@student.42warsaw.pl>    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/09 16:36:15 by akonstan          #+#    #+#             */
/*   Updated: 2026/12/23 19:34:47 by akonstan         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#ifndef HTTPREQUESTTARGET_HPP
# define HTTPREQUESTTARGET_HPP

# include <string>

class HttpRequestTarget{
	private:
		std::string _scheme;
		std::string _host;
		std::string _port;
		std::string _path;
		std::string _query;
		std::string _target;
	public:
		HttpRequestTarget();
		~HttpRequestTarget();

		const std::string& getScheme() const;
		const std::string& getHost() const;
		const std::string& getPort() const;
		const std::string& getPath() const;
		const std::string& getQuery() const;
		const std::string& getTarget() const;

		void setScheme(const std::string& scheme);
		void setHost(const std::string& host);
		void setPort(const std::string& port);
		void setPath(const std::string& path);
		void setQuery(const std::string& query);
		void setTarget(const std::string& target);
		void normalizePath();
};
#endif
