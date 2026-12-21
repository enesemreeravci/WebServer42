/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   MimeTable.cpp                                      :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: akonstan <akonstan@student.42warsaw.pl>    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/20 16:25:16 by akonstan          #+#    #+#             */
/*   Updated: 2026/12/21 14:48:55 by akonstan         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "MimeTable.hpp"

MimeTable::MimeTable(){
	static const struct {
    const char* ext;
    const char* type;
} kDefaults[] = {
    	// Web core & plain text
    	{"html",        "text/html"},
    	{"htm",         "text/html"},
    	{"css",         "text/css"},
    	{"js",          "text/javascript"},
    	{"mjs",         "text/javascript"},
    	{"txt",         "text/plain; charset=utf-8"},
    	{"csv",         "text/csv; charset=utf-8"},
    	{"md",          "text/markdown; charset=utf-8"},
    	{"xml",         "application/xml"},

    	// Data & web artifacts
    	{"json",        "application/json"},
    	{"webmanifest", "application/manifest+json"},
    	{"wasm",        "application/wasm"},

    	// Images
    	{"png",         "image/png"},
    	{"jpg",         "image/jpeg"},
    	{"jpeg",        "image/jpeg"},
    	{"gif",         "image/gif"},
    	{"svg",         "image/svg+xml"},
    	{"webp",        "image/webp"},
    	{"avif",        "image/avif"},
    	{"ico",         "image/x-icon"},
    	{"bmp",         "image/bmp"},
    	{"tif",         "image/tiff"},
    	{"tiff",        "image/tiff"},

	    // Fonts
    	{"woff",        "font/woff"},
    	{"woff2",       "font/woff2"},
    	{"ttf",         "font/ttf"},
    	{"otf",         "font/otf"},

    	// Audio
    	{"mp3",         "audio/mpeg"},
    	{"wav",         "audio/wav"},
    	{"ogg",         "audio/ogg"},
    	{"m4a",         "audio/mp4"},
    	{"aac",         "audio/aac"},
    	{"flac",        "audio/flac"},
    	{"weba",        "audio/webm"},

    	// Video
	    {"mp4",         "video/mp4"},
    	{"webm",        "video/webm"},
    	{"ogv",         "video/ogg"},
    	{"mov",         "video/quicktime"},
    	{"avi",         "video/x-msvideo"},
    	{"mkv",         "video/x-matroska"},

	    // Documents
	    {"pdf",         "application/pdf"},
	    {"rtf",         "application/rtf"},
	    {"doc",         "application/msword"},
	    {"docx",        "application/vnd.openxmlformats-officedocument.wordprocessingml.document"},
	    {"xls",         "application/vnd.ms-excel"},
	    {"xlsx",        "application/vnd.openxmlformats-officedocument.spreadsheetml.sheet"},
	    {"ppt",         "application/vnd.ms-powerpoint"},
	    {"pptx",        "application/vnd.openxmlformats-officedocument.presetoLower(ntationml.presentation"},

    	// Archives & generic binary
    	{"zip",         "application/zip"},
    	{"gz",          "application/gzip"},
    	{"tar",         "application/x-tar"},
    	{"7z",          "application/x-7z-compressed"},
    	{"rar",         "application/vnd.rar"},
    	{"bin",         "application/octet-stream"}
	};

	const std::size_t count = sizeof(kDefaults) / sizeof(kDefaults[0]);
    for (std::size_t i = 0; i < count; ++i) {
            _mime_table[kDefaults[i].ext] = kDefaults[i].type;
    }
}

MimeTable::~MimeTable(){};

void MimeTable::addType(const std::string& ext, const std::string& type){
	_mime_table[ext] = type;
}

const std::string MimeTable::getType(const std::string& filepath){
	std::string filename;
	size_t filename_start = filepath.rfind('/');
	if (filename_start == std::string::npos)
		filename = filepath;
	else
		filename = filepath.substr(filename_start + 1);

	size_t ext_start = filename.rfind('.');
	if (ext_start == std::string::npos || ext_start == 0 || ext_start + 1 >= filename.size())
		return "application/octet-stream";

	std::string ext = filename.substr(ext_start + 1);
	toLower(ext);
	std::map<std::string, std::string>::const_iterator cit = _mime_table.find(ext);
	if (cit != _mime_table.cend())
		return cit->second;
	return "application/octet-stream";

}

static void toLower(std::string& str){
	for (std::string::iterator it = str.begin(); it != str.end(); ++it){
    	if (*it >= 'A' && *it <= 'Z')
        	*it = static_cast<char>(*it + 'a' - 'A');
	}
}
