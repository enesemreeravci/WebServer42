/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   MimeTable.hpp                                      :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: akonstan <akonstan@student.42warsaw.pl>    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/20 15:55:09 by akonstan          #+#    #+#             */
/*   Updated: 2026/12/21 14:48:27 by akonstan         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#ifndef MIMETABLE_HPP
# define MIMETABLE_HPP
# include <map>
# include <string>

class MimeTable{
	private:
		std::map<std::string, std::string> _mime_table;
	public:
		MimeTable();
		~MimeTable();

		void addType(const std::string& ext, const std::string& type);
		const std::string getType(const std::string& filepath);
};
#endif
