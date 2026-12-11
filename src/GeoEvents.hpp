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

#pragma once

#include <vector>
#include <memory>
#include <Spoon.hpp>


class GeoEventListener;

class GeoEvent
{
public:
    GeoEvent() = default;
    explicit GeoEvent(const GeoEvent& other) = delete;
    virtual ~GeoEvent() = default;

};

using PtrGeoEvent = std::shared_ptr<GeoEvent>;

class GeoEventsConfig
{
public:
    GeoEventsConfig() = default;
    explicit GeoEventsConfig(const GeoEventsConfig& other) = delete;
    virtual ~GeoEventsConfig() = default;

    virtual void getEvents() = 0;
    static std::vector<std::shared_ptr<GeoEventsConfig>> getServices();
protected:
    static std::vector<std::shared_ptr<GeoEventsConfig>> services;
};

using PtrGeoEventsConfig = std::shared_ptr<GeoEventsConfig>;


class UsgsEventsConfig
: public GeoEventsConfig
{
public:
    UsgsEventsConfig();
    explicit UsgsEventsConfig(const UsgsEventsConfig& other) = delete;
    virtual ~UsgsEventsConfig() = default;
    static constexpr auto URL_PAST_DAY_HOST{"https://earthquake.usgs.gov"};
    static constexpr auto URL_PAST_DAY_PATH{"/earthquakes/feed/v1.0/summary/significant_day.geojson"};
    void onSignalReceived(const Glib::ustring& error, int status, SpoonMessageStream* message);

     void getEvents() override;
protected:
    std::unique_ptr<SpoonSession> m_spoonSession;
};


