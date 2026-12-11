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

#include <iostream>
#include<JsonHelper.hpp>

#include "EarthEvents.hpp"

#include "../../../../../usr/include/c++/16/vector"

std::vector<std::shared_ptr<GeoEventsConfig>> GeoEventsConfig::services;

std::vector<PtrGeoEventsConfig>
GeoEventsConfig::getServices()
{
    if (services.empty()) {
        auto usgsEventsConfig = std::make_shared<UsgsEventsConfig>();
        services.emplace_back(std::move(usgsEventsConfig));
    }
    return services;
}


UsgsEventsConfig::UsgsEventsConfig()
: m_spoonSession{std::make_unique<SpoonSession>("Soup client")}
{
}

void
UsgsEventsConfig::onSignalReceived(const Glib::ustring& error, int status, SpoonMessageStream* message)
{
    if (error.empty() ) {
        if (status == SpoonMessage::OK) {
            auto gs = message->get_stream();
            if (gs != nullptr) {
                try {
                    JsonHelper jsonHelper;
                    jsonHelper.load_data(gs);
                    auto root = jsonHelper.get_root_object();
                    auto meta = json_object_get_object_member(root, "metadata");
                    Glib::ustring api = json_object_get_string_member(meta, "api");
                    int count = json_object_get_int_member(meta, "count");
                    int stat = json_object_get_int_member(meta, "status");
                    std::cout << "UsgsEventsConfig::onSignalReceived"
                              << " api " << api
                              << " count " << count
                              << " stat " << stat << std::endl;
                    auto feats = json_object_get_array_member(root, "features");
                    auto arrCount = json_array_get_length(feats);
                    std::cout << "UsgsEventsConfig::onSignalReceived arr count " << arrCount << std::endl;
                    for (guint i = 0; i < arrCount; ++i) {
                        auto feat = json_array_get_object_element(feats, i);
                        auto prop = json_object_get_object_member(feat, "properties");
                        auto mag = json_object_get_double_member(prop, "mag");
                        Glib::ustring place = json_object_get_string_member(prop, "place");
                        auto time = json_object_get_int_member(prop, "time");
                        std::cout << "UsgsEventsConfig::onSignalReceived " << i << " = "
                                  << mag << " " << place << " " << time << std::endl;
                    }
                }
                catch (const JsonException& exc) {
                    std::cout << "UsgsEventsConfig::onSignalReceived error read json " << exc.what() << std::endl;
                }
            }
            else {
                std::cout << "UsgsEventsConfig::onSignalReceived no stream!" << std::endl;
            }
        }
        else {
            std::cout << "UsgsEventsConfig::onSignalReceived status: " << status << " " << SpoonMessage::decodeStatus(status) << std::endl;
        }
    }
    else {
        std::cout << "UsgsEventsConfig::onSignalReceived error: " << error << std::endl;
    }
}

void
UsgsEventsConfig::getEvents()
{
    auto msg = std::make_shared<SpoonMessageStream>(URL_PAST_DAY_HOST, URL_PAST_DAY_PATH);
    msg->signal_receive().connect(sigc::mem_fun(*this, &UsgsEventsConfig::onSignalReceived));
    m_spoonSession->send(msg);
}
