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
#include <algorithm>
#include <cmath>
#include <psc_i18n.hpp>

#include "GeoEventLayer.hpp"
#include "GlSphereView.hpp"
#include "SphereGlArea.hpp"
#include "Config.hpp"

GeoEventLayer::GeoEventLayer(GlSphereView* glSphereView)
: m_glSphereView{glSphereView}
{
}

void
GeoEventLayer::notifyGeoEvents(psc::geo::EventType eventType, const std::string& error, const std::vector<psc::geo::PtrFeature>& features)
{
    m_queryStarted = false;
    if (!error.empty()) {
        psc::log::Log::logAdd(psc::log::Level::Error, [&] {
            return psc::fmt::format("notifyGeoEvents {} error {} "
                , static_cast<int>(eventType), error);
        });
    }
    else {
        psc::log::Log::logAdd(psc::log::Level::Info, [&] {
            return psc::fmt::format("notifyGeoEvents {} got {} "
                , static_cast<int>(eventType), features.size());
        });
    }
    updateGeoFeatGeom(features, false);
    if (m_queryDefered) {
        m_queryDefered = false;
        startQuery();
    }
}

void
GeoEventLayer::notifySubscription(const std::string& error, int status, psc::geo::EventType eventType, const std::vector<psc::geo::PtrFeature>& features)
{
    psc::log::Log::logAdd(psc::log::Level::Info, [&] {
        return psc::fmt::format("notifyGeoWebsock error {} status {} type {} got {} ", error, status, static_cast<int>(eventType), features.size());
    });
    if (!features.empty()) {
        updateGeoFeatGeom(features, true);
    }
}

void
GeoEventLayer::checkUpdate()
{
    if (m_eventsConfig) {
        if (m_eventsConfig->isUpdate()) {
            auto subscribable = std::dynamic_pointer_cast<psc::geo::SubscribeEvents>(m_eventsConfig);
            if (subscribable && !subscribable->checkEventsSubscribed()) {   // in case we lost our subscription
                subscribable->subscribe();
            }
            startQuery();
        }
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
GeoEventLayer::clearListener()
{
    if (m_connect.connected()) {
        m_connect.disconnect();    // remove possible subscription
    }
    if (auto subscribable = std::dynamic_pointer_cast<psc::geo::SubscribeEvents>(m_eventsConfig)) {
        subscribable->unsubscribe();    // ensure the web connection will close (probably not exactly required, since we switched to a single reference to event-source...)
    }
    m_eventsConfig.reset();
    std::vector<psc::geo::PtrFeature> features;
    updateGeoFeatGeom(features, false); // clear displayed
}

bool
GeoEventLayer::setGeoEvents(const Glib::ustring& service
    , int updateSeconds
    , int pastHours
    , int minMagnitude)
{
    bool query{};
    if (service.empty()) {
        clearListener();
    }
    else if (!m_eventsConfig || m_eventsConfig->getName() != service) {
        clearListener();
        auto serv = psc::geo::GeoEventsConfig::createService(service);
        if (serv) {
            m_eventsConfig = serv;
            m_eventsConfig->signal_events_notification().connect(
                sigc::mem_fun(*this, &GeoEventLayer::notifyGeoEvents));
            if (auto subscribable = std::dynamic_pointer_cast<psc::geo::SubscribeEvents>(m_eventsConfig)) {                  // use subscription if possible
                m_connect = subscribable->signal_subscribe().connect(
                        sigc::mem_fun(*this, &GeoEventLayer::notifySubscription));
                subscribable->subscribe();
            }
            query = true;
        }
        else {
            std::cout << "GeoEventLayer::setGeoEvents " << service << " no service created!" << std::endl;
        }
    }
    if (m_eventsConfig) {
        if (auto subscribable = std::dynamic_pointer_cast<psc::geo::SubscribeEvents>(m_eventsConfig)) {
            std::chrono::hours hourUpd{1};      // if subscription is used, keep updating every hour
            m_eventsConfig->setUpdateInterval(hourUpd);
        }
        else {
            std::chrono::seconds secUpd(updateSeconds);
            m_eventsConfig->setUpdateInterval(secUpd);
        }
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

// collect all id's (keys) as a set
std::set<Glib::ustring>
GeoEventLayer::buildEventIdSet(const std::vector<psc::geo::PtrFeature>& geoFeatures)
{
    std::set<Glib::ustring> insertCodes;
    if (m_eventsConfig) {   // collect all id's (keys) as a set
        std::ranges::for_each(geoFeatures, [&] (const psc::geo::PtrFeature& geoFeat) {
            auto props = geoFeat->getProperties();
            auto code = m_eventsConfig->getId(props);
            insertCodes.insert(code);
        });
    }
    return insertCodes;
}

// check existing, remove outdated geometries, remove existing from set
void
GeoEventLayer::checkExistingGeom(std::set<Glib::ustring>& insertCodes, bool additional)
{
    //Glib::DateTime queryLimit;
    //if (m_eventsConfig) {
    //    queryLimit = m_eventsConfig->getQueryTimeLimit();
    //}
    for (auto iter = m_geoFeatureGeoms.begin();  iter != m_geoFeatureGeoms.end();  ) {
        auto featGeom = *iter;
        if (auto lFeatGeom = featGeom.lease()) {
            auto featName = lFeatGeom->getName();
            auto iterCode = insertCodes.find(featName);
            if (!additional) {  // if processing full set remove missing
                //bool outdated{};    // prefere requerying to remove outdated
                //if (queryLimit && m_eventsConfig) { // in case of subscritpion expire outdated -> prefere once in while reading full set
                //    auto dt = lFeatGeom->getDateTime(m_eventsConfig);
                //    outdated = dt.compare(queryLimit) < 0;
                //}
                if (iterCode == insertCodes.end()) {
                    //std::cout << "remove geo feat " << featName << std::endl;
                    featGeom.resetAll();
                    iter = m_geoFeatureGeoms.erase(iter);
                 }
                 else {
                    // lFeatGeom->setProperties(); consider updating properties in case sth. changed
                    insertCodes.erase(iterCode);    // remove matching entry so only those to add remain
                    ++iter;
                 }
            }
            else {          // in case of additional remove existing, as we expect updates for this case
                if (iterCode != insertCodes.end()) {
                    featGeom.resetAll();
                    iter = m_geoFeatureGeoms.erase(iter);
                }
                else {
                    ++iter;
                }
            }
        }
        else {
            auto remGeom = featGeom;
            iter = m_geoFeatureGeoms.erase(iter);
            remGeom.resetAll();
        }
    }
}

// insertCodes the set contains all id's we need to add
void
GeoEventLayer::createAddedGeom(std::set<Glib::ustring>& insertCodes
        , const std::vector<psc::geo::PtrFeature>& geoFeatures)
{
    if (m_eventsConfig) {
        auto markContext = m_glSphereView->getMarkContext();
        std::ranges::for_each(geoFeatures, [&](const psc::geo::PtrFeature& geoFeat){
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
        });
    }
}


void
GeoEventLayer::updateGeoFeatGeom(const std::vector<psc::geo::PtrFeature>& geoFeatures, bool additional)
{
    m_glSphereView->getNaviGlArea()->make_current();
    std::set<Glib::ustring> insertCodes;
    if (m_eventsConfig) {
        insertCodes = buildEventIdSet(geoFeatures);
    }
    checkExistingGeom(insertCodes, additional);
    createAddedGeom(insertCodes, geoFeatures);
    m_glSphereView->getNaviGlArea()->queue_draw();
}

void
GeoEventLayer::showInfo(const psc::gl::aptrGeom2& selected)
{
    auto geoFeat = psc::mem::dynamic_pointer_cast<GeoFeatureGeom>(selected);
    auto config = std::dynamic_pointer_cast<Config>(m_glSphereView->get_config());
    if (geoFeat && m_eventsConfig && config) {
        if (auto lGeoFeat = geoFeat.lease()) {
            double selectDegrees = config->getGeoEventsSelectDegrees();
            auto features = lGeoFeat->getFeature();
            auto info = m_eventsConfig->getInfo(features->getProperties());
            auto geom = features->getGeometry();
            auto pnt = std::dynamic_pointer_cast<psc::geo::Point>(geom);
            if (pnt) {
                auto pos = pnt->getCoordinate();
                //info += Glib::ustring::sprintf("Pos: %lf %lf\n", , pos.getLatitude()pos.getLongitude());
                std::vector<psc::mem::active_ptr<GeoFeatureGeom>> additionalGeoms;
                additionalGeoms.reserve(16);
                std::ranges::copy_if(m_geoFeatureGeoms, std::back_inserter(additionalGeoms)
                    ,[&] (const psc::mem::active_ptr<GeoFeatureGeom>& geoNeigbFeat) {
                        bool ret{};
                        if (geoNeigbFeat != geoFeat) {  // don't add same
                            if (auto lGeoNeigbFeat = geoNeigbFeat.lease()) {
                                auto featuresNeigb = lGeoNeigbFeat->getFeature();
                                auto geomNeigb = featuresNeigb->getGeometry();
                                auto pntNeigb = std::dynamic_pointer_cast<psc::geo::Point>(geomNeigb);
                                if (pntNeigb) {
                                    auto posNeigb = pntNeigb->getCoordinate();
                                    auto dist = std::hypot(pos.getLatitude() - posNeigb.getLatitude(),
                                                   pos.getLongitude() - posNeigb.getLongitude());
                                    //std::cout << "Neighb " << posNeigb.getLatitude() << " " << posNeigb.getLongitude()
                                    //          << " dist " << dist << std::endl;
                                    if (dist <= selectDegrees) {
                                        double distM = pos.estimatedSphereDistance(posNeigb);
                                        lGeoNeigbFeat->setDistance(distM);
                                        ret = true;
                                    }
                                }
                            }
                        }
                        return ret;
                });
                // sort neighbours from closest
                // sort neighbours from closest
                std::ranges::sort(additionalGeoms, [](
                      const psc::mem::active_ptr<GeoFeatureGeom>& geoNeigbA
                    , const psc::mem::active_ptr<GeoFeatureGeom>& geoNeigbB)->bool {
                        auto lGeoNeigbA = geoNeigbA.lease();
                        auto lGeoNeigbB = geoNeigbB.lease();
                        if (lGeoNeigbA && lGeoNeigbB) {
                            return lGeoNeigbA->getDistance() < lGeoNeigbB->getDistance();
                        }
                        return false;
                });
                info.reserve(256 * additionalGeoms.size());
                std::ranges::for_each(additionalGeoms, [&] (const psc::mem::active_ptr<GeoFeatureGeom>& geoNeigbFeat) {
                    //info += Glib::ustring::sprintf("Pos: %lf %lf\n", posNeigb.getLongitude(), posNeigb.getLatitude());
                    if (auto lGeoNeigbFeat = geoNeigbFeat.lease()) {
                        auto features = lGeoFeat->getFeature();
                        info += Glib::ustring::sprintf(_("\nDistance: ~%.1lf km\n"), lGeoNeigbFeat->getDistance() / M_TO_KM);
                        info += m_eventsConfig->getInfo(features->getProperties());
                    }
                });
                m_glSphereView->showMessage(info);
            }
        }
    }
    else {
        std::cout << "Not able to show info"
                  << " geoFeature " << reinterpret_cast<void*>(geoFeat.get())
                  << " eventsConfig " << reinterpret_cast<void*>(m_eventsConfig.get())
                  << " config " << reinterpret_cast<void*>(config.get()) << std::endl;
    }
}