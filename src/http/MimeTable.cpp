/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   MimeTable.cpp                                      :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: akonstan <akonstan@student.42warsaw.pl>    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/20 16:25:16 by akonstan          #+#    #+#             */
/*   Updated: 2026/12/20 16:35:51 by akonstan         ###   ########.fr       */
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
    	{"txt",         "text/plain"},
    	{"csv",         "text/csv"},
    	{"md",          "text/markdown"},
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
	    {"pptx",        "application/vnd.openxmlformats-officedocument.presentationml.presentation"},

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
            _types[kDefaults[i].ext] = kDefaults[i].type;
    }
}
