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

#include <glibmm.h>

#include "../../../../../usr/include/cairo/cairo.h"
#include "GeoEventLayer.hpp"
#include "GlSphereView.hpp"
#include "SphereGlArea.hpp"

GeoEventLayer::GeoEventLayer(GlSphereView* glSphereView)
: m_glSphereView{glSphereView}
{
}

void
GeoEventLayer::notifyGeoEvents(psc::geo::EventType eventType, const std::vector<psc::geo::PtrFeature>& features)
{
    m_glSphereView->getLog()->log(psc::log::Level::Info, [&] {
        return psc::fmt::format("notifyGeoEvents {} got {} ", static_cast<int>(eventType), features.size());
    });
    updateGeoFeatGeom(features);
    m_queryStarted = false;
    if (m_queryDefered) {
        m_queryDefered = false;
        startQuery();
    }
}

void
GeoEventLayer::startQuery()
{
    if (m_eventsConfig) {
        if (!m_queryStarted) {
            m_queryStarted = true;
            m_eventsConfig->getEvents();    // for the changed display request an update
        }
        else {
            m_queryDefered = true;
        }
    }
}

void
GeoEventLayer::notifyGeoError(psc::geo::EventType eventType, const std::string& error)
{
    m_glSphereView->getLog()->log(psc::log::Level::Error, [&] {
        return psc::fmt::format("request notifyGeoError {} error {}", static_cast<int>(eventType), error);
    });
    std::vector<psc::geo::PtrFeature> features;
    updateGeoFeatGeom(features);    // remove display as we encountered an error
    m_queryStarted = false;
    if (m_queryDefered) {
        m_queryDefered = false;
        startQuery();
    }
}

bool
GeoEventLayer::setGeoEvents(const Glib::ustring& service
    , int updateSeconds
    , int pastHours
    , int minMagnitude)
{
    bool query{};
    if (service.empty()) {
        m_eventsConfig.reset();
        std::vector<psc::geo::PtrFeature> features;
        updateGeoFeatGeom(features);
    }
    else if (!m_eventsConfig || m_eventsConfig->getName() != service) {
        if (m_eventsConfig) {
            m_eventsConfig->removeListener(this);
            m_eventsConfig.reset();
        }
        auto servs = psc::geo::GeoEventsConfig::getServices();
        for (auto& serv : servs) {
            if (serv->getName() == service) {
                m_eventsConfig = serv;
                m_eventsConfig->addListener(this);
                query = true;
                break;
            }

        }
    }
    if (m_eventsConfig) {
        std::chrono::seconds secUpd{updateSeconds};
        m_eventsConfig->setUpdateInterval(secUpd);
        std::chrono::hours pastQuery{pastHours};
        if (pastQuery != m_eventsConfig->getQueryTimeRange()) {
            m_eventsConfig->setQueryTimeRange(pastQuery);
            query = true;
        }
        if (minMagnitude != m_eventsConfig->getMinMagnitude()) {
            m_eventsConfig->setMinMagnitude(minMagnitude);
            query = true;
        }
        if (query) {
            startQuery();
        }
    }
    return true;
}

void
GeoEventLayer::updateGeoFeatGeom(const std::vector<psc::geo::PtrFeature>& geoFeatures)
{
    m_glSphereView->getNaviGlArea()->make_current();
    std::set<Glib::ustring> insertCodes;
    if (m_eventsConfig) {   // collect all id's (keys) as a set
        for (auto& geoFeat : geoFeatures) {
            auto props = geoFeat->getProperties();
            auto code = m_eventsConfig->getId(props);
            insertCodes.insert(code);
        }
    }
    // check existing geometries, remove outdated, remove existing from set
    for (auto iter = m_geoFeatureGeoms.begin();  iter != m_geoFeatureGeoms.end();  ) {
        auto featGeom = *iter;
        if (auto lFeatGeom = featGeom.lease()) {
            auto featName = lFeatGeom->getName();
            auto iterCode = insertCodes.find(featName);
            if (iterCode == insertCodes.end()) {
                //std::cout << "remove geo feat " << featName << std::endl;
                auto text = lFeatGeom->getText();
                text.resetAll();
                featGeom.resetAll();
                iter = m_geoFeatureGeoms.erase(iter);
            }
            else {
                insertCodes.erase(iterCode);    // remove matching entry
                ++iter;
            }
        }
        else {
            auto remGeom = featGeom;
            iter = m_geoFeatureGeoms.erase(iter);
            remGeom.resetAll();
        }
    }
    auto markContext = m_glSphereView->getMarkContext();
    if (m_eventsConfig) {   // the set contains all id's we need to add
        for (auto& geoFeat : geoFeatures) {
            auto props = geoFeat->getProperties();
            auto code = m_eventsConfig->getId(props);
            auto iterCode = insertCodes.find(code);
            if (iterCode != insertCodes.end()) {    // these we need to add
                //std::cout << "Adding geo feat " << code << std::endl;
                auto geom = geoFeat->getGeometry();
                auto pnt = std::dynamic_pointer_cast<psc::geo::Point>(geom);
                if (pnt) {
                    auto addingGeom{GeoFeatureGeom::create(
                        m_glSphereView->getMarkContext()
                        , geoFeat
                        , m_glSphereView->getEarthTextContext()
                        , m_glSphereView->getFont()
                        , m_eventsConfig)};
                    if (auto lAddingGeom = addingGeom.lease()) {
                        lAddingGeom->setName(code);
                        lAddingGeom->create_vao();
                    }
                    markContext->addGeometry(addingGeom);
                    m_geoFeatureGeoms.push_back(addingGeom);
                }
                else {
                    std::cout << "Expecting point for geo event " << code << std::endl;
                }
            }
        }
    }
    m_glSphereView->getNaviGlArea()->queue_draw();
}

void
GeoEventLayer::showInfo(const psc::gl::aptrGeom2& selected)
{
    auto geoFeat = psc::mem::dynamic_pointer_cast<GeoFeatureGeom>(selected);
    if (geoFeat && m_eventsConfig) {
        if (auto lGeoFeat = geoFeat.lease()) {
            auto features = lGeoFeat->getFeature();
            auto info  = m_eventsConfig->getInfo(features->getProperties());
            m_glSphereView->showMessage(info);
        }
    }
}