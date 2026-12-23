/* -*- Mode: c++; indent-tabs-mode: t; c-basic-offset: 4; tab-width: 4; coding: utf-8; -*-  */
/*
 * Copyright (C) 2018 rpf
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

#include <iostream>
#include <psc_format.hpp>
#include <Log.hpp>
#include <StringUtils.hpp>
#include <Weather.hpp>
#include <RealEarth.hpp>
#include <WebMapService.hpp>
#include <cmath>

#include "Config.hpp"

Config::Config()
: WeatherConfig(CONF_FILENAME)
{
}

std::string
Config::get_main_config_group()
{
    return GRP_MAIN;
}

int
Config::getLatitude()
{
    return getInteger(GRP_MAIN, LATITUDE, 0);
}

void
Config::setLatitude(int lat)
{
    setInteger(GRP_MAIN, LATITUDE, lat);
}

int
Config::getLongitude()
{
    return getInteger(GRP_MAIN, LONGITUDE, 0);
}

void
Config::setLongitude(int lon)
{
    setInteger(GRP_MAIN, LONGITUDE, lon);
}

std::string
Config::getDayTextureFile()
{
    return getString(GRP_MAIN, DAYTEX);
}

void
Config::setDayTextureFile(std::string dayTextureFile)
{
    setString(GRP_MAIN, DAYTEX, dayTextureFile);
}

Glib::RefPtr<Gio::File>
Config::getTimezoneDir()
{
    Glib::RefPtr<Gio::File> tzDirFile;
    if (m_config->has_key(GRP_MAIN, TIMEZONE_DIR)) {
        auto tzDir = m_config->get_string(GRP_MAIN, TIMEZONE_DIR);
        tzDirFile = Gio::File::create_for_path(tzDir);
    }
    return tzDirFile;
}

void
Config::setTimezoneDir(const Glib::RefPtr<Gio::File>& tzDir)
{
    m_config->set_string(GRP_MAIN, TIMEZONE_DIR, tzDir->get_path());
}

std::string
Config::getNightTextureFile()
{
    return getString(GRP_MAIN, NIGHTTEX);
}

void
Config::setNightTexureFile(std::string nightTextureFile)
{
    setString(GRP_MAIN, NIGHTTEX, nightTextureFile);
}

float
Config::getAmbient()
{
    return static_cast<float>(getDouble(GRP_MAIN, AMBIENT, 0.67f));
}

void
Config::setAmbient(float ambient)
{
    setDouble(GRP_MAIN, AMBIENT, ambient);
}

float
Config::getDiffuse()
{
    return static_cast<float>(getDouble(GRP_MAIN, DIFFUSE, 700.0f));
}

void
Config::setDiffuse(float diffuse)
{
    setDouble(GRP_MAIN, DIFFUSE, diffuse);
}

float
Config::getSpecular()
{
    return static_cast<float>(getDouble(GRP_MAIN, SPECULAR, 700.0f));
}

void
Config::setSpecular(float specular)
{
    setDouble(GRP_MAIN, SPECULAR, specular);
}

float
Config::getTwilight()
{
    return static_cast<float>(getDouble(GRP_MAIN, TWILIGHT, 0.08f));
}

void
Config::setTwilight(float twilight)
{
    setDouble(GRP_MAIN, TWILIGHT, twilight);
}

float
Config::getSpecularPower()
{
    return static_cast<float>(getDouble(GRP_MAIN, SPECULAR_POWER, 5.0f));
}

void
Config::setSpecularPower(float specular_power)
{
    setDouble(GRP_MAIN, SPECULAR_POWER, specular_power);
}

float
Config::getDistance()
{
    return static_cast<float>(getDouble(GRP_MAIN, DISTANCE, 100.0f));
}

void
Config::setDistance(float distance)
{
    setDouble(GRP_MAIN, DISTANCE, distance);
}

const std::string
Config::getTimeFormat()
{
    return getString(GRP_MAIN, TIME_FORMAT, "%c\\n%D");
}

void
Config::setTimeFormat(const std::string& timeFormat)
{
    setString(GRP_MAIN, TIME_FORMAT, timeFormat);
}

void
Config::setGeoJsonFile(const Glib::ustring& geoJsonFile)
{
    setString(GRP_MAIN, GEO_JSON_FILE, geoJsonFile);
}


Glib::ustring
Config::getGeoJsonFile()
{
    return getString(GRP_MAIN, GEO_JSON_FILE);
}

void
Config::setGeoEventsService(const Glib::ustring& geoEvents)
{
    setString(GRP_MAIN, GEO_EVENTS_SERVICE, geoEvents);
}

Glib::ustring
Config::getGeoEventsService()
{
    return getString(GRP_MAIN, GEO_EVENTS_SERVICE);
}

void
Config::setGeoEventsIntervalSeconds(int seconds)
{
    return setInteger(GRP_MAIN, GEO_EVENTS_INTERVAL, seconds);
}

int
Config::getGeoEventsIntervalSeconds()
{
    return getInteger(GRP_MAIN, GEO_EVENTS_INTERVAL, 300);
}

void
Config::setGeoEventsPastTimeHours(int hours)
{
    return setInteger(GRP_MAIN, GEO_EVENTS_PAST_TIME, hours);
}

int
Config::getGeoEventsPastTimeHours()
{
    return getInteger(GRP_MAIN, GEO_EVENTS_PAST_TIME, 12);
}

void
Config::setGeoEventsMagnitude(int richter)
{
    return setInteger(GRP_MAIN, GEO_EVENTS_MAGNITUDE, richter);
}

int
Config::getGeoEventsMagnitude()
{
    return getInteger(GRP_MAIN, GEO_EVENTS_MAGNITUDE,  4);
}

void
Config::setGeoEventsSelectDegrees(int degrees)
{
    return setInteger(GRP_MAIN, GEO_EVENTS_SELECT_DEGREE, degrees);
}

int
Config::getGeoEventsSelectDegrees()
{
    return getInteger(GRP_MAIN, GEO_EVENTS_SELECT_DEGREE,  3);
}


Glib::ustring
Config::getTimerValue()
{
    Glib::ustring timerValue;
    if (m_config->has_group(GRP_TIME)
     && m_config->has_key(GRP_TIME, TIMER_VALUE))
        timerValue = m_config->get_string(GRP_TIME, TIMER_VALUE);
    return timerValue;
}

void
Config::setTimerValue(const Glib::ustring& timer)
{
    m_config->set_string(GRP_TIME, TIMER_VALUE, timer);
}

Glib::ustring
Config::getTimeValue()
{
    Glib::ustring timeValue;
    if (m_config->has_group(GRP_TIME)
     && m_config->has_key(GRP_TIME, TIME_VALUE))
        timeValue = m_config->get_string(GRP_TIME, TIME_VALUE);
    return timeValue;
}

void
Config::setTimeValue(const Glib::ustring& time)
{
    m_config->set_string(GRP_TIME, TIME_VALUE, time);
}
