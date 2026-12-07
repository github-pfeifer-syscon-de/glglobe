/* -*- Mode: c++; c-basic-offset: 4; tab-width: 4; coding: utf-8; -*-  */
/*
 * Copyright (C) 2026 RPf
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 */

#include <MarkContext.hpp>
#include <TextContext.hpp>
#include <Font2.hpp>
#include <glibmm.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <iostream>
#include <fstream>
#include <sstream>
#include <unistd.h>
#include <glm/trigonometric.hpp>  //radians

#include "TimezoneLayer.hpp"
#include "Config.hpp"
#include "TimezoneInfo.hpp"

TimezoneLayer::TimezoneLayer(const std::shared_ptr<Config>& config)
{
    auto tzDir = config->getTimezoneDir();
    if (!tzDir || !tzDir->query_exists()) {
#       ifdef __WIN32__
        auto dataDir = Gio::File::create_for_path(PACKAGE_DATA_DIR);
        tzDir = dataDir->resolve_relative_path("../zoneinfo");
#       else
        tzDir = Gio::File::create_for_path("/usr/share/zoneinfo");
#       endif
        config->setTimezoneDir(tzDir);
    }
    auto name = tzDir->get_child("zone1970.tab");
    //psc::log::Log::logAdd(psc::log::Level::Info,
    //        psc::fmt::format( "TimezoneInfo::TimezoneInfo name {} ret: {} mode: {}", name, ret, sb.st_mode ));
    if (!name->query_exists()) {
        name = tzDir->get_child("zone.tab");
        //psc::log::Log::logAdd(psc::log::Level::Info,
        //        psc::fmt::format( "TimezoneInfo::TimezoneInfo name {} ret: {} mode: {}", name, ret, sb.st_mode ));
        if (!name->query_exists()) {
            psc::log::Log::logAdd(psc::log::Level::Error,
                    psc::fmt::format( "TimezoneInfo::TimezoneInfo name {} not timezone available.", name->get_path()));
            // alternative: const gchar *reg_key = "SOFTWARE\\Microsoft\\Windows NT\\CurrentVersion\\Time Zones\\";
            //  if (RegQueryValueExA (key, "Std", nullptr, nullptr, (LPBYTE)&(tzi.StandardName), &size) != ERROR_SUCCESS)
            //  see https://github.com/GNOME/glib/blob/master/glib/gtimezone.c
            //  but this has no position info?
            //const char *msyshome = getenv("MSYS_HOME");
            //if (msyshome != nullptr) {
            //    name = psc::fmt::format("{}/share/zoneinfo/zone1970.tab", msyshome);
            //    ret = stat(name.c_str(), &sb);
            //}
        }
    }

    std::ifstream  stat;
    std::ios_base::iostate exceptionMask = stat.exceptions() | std::ios::failbit | std::ios::badbit | std::ios::eofbit;
    stat.exceptions(exceptionMask);
    try {
        stat.open(name->get_path());        /* Open tz file  */
        if (stat.is_open()) {
            while (!stat.eof()) {
                std::string str;
                std::getline(stat, str);
                std::string::size_type pos = str.find("#");    // these are comments
                if (pos != 0) {
                    Tz tz(str);
                    if (tz.isValid()) {
                        zones.emplace_back(std::move(tz));
                    }
                }
            }
        }
        else {
            psc::log::Log::logAdd(psc::log::Level::Warn, [&] {
                return psc::fmt::format("Timezone reading {} not opened", name->get_path());
            });
            //std::cerr << name << " coud not be read, no timzone info will be available." << std::endl;
        }
    }
    catch (const std::ios_base::failure &e) {
        if (!stat.eof()) {  // as we may hit eof while reading ...
            psc::log::Log::logAdd(psc::log::Level::Warn, [&] {
                return psc::fmt::format("Timezone reading {} {}", name->get_path(), e);
            });
        }
    }
    if (stat.is_open()) {
        stat.close();
    }
}

void
TimezoneLayer::updateTime() {
    for (auto& tz : zones) {
        tz.updateTime();
    }
}

void
TimezoneLayer::createGeometry(MarkContext *markContext, TextContext *earthTextContext, const std::shared_ptr<psc::gl::Font2>& font) {
    for (auto& tz : zones) {
        tz.createGeometry(markContext, earthTextContext, font);
    }
}

void
TimezoneLayer::setAllVisible(bool visible) {
    for (auto& tz : zones) {
        tz.setVisible(visible);
    }
}

void
TimezoneLayer::setDotVisible(bool visible) {
    for (auto& tz : zones) {
        tz.setDotVisible(visible);
    }
}
