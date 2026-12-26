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
#include <Geom2.hpp>
#include <sigc++/sigc++.h>

#include "GeoFeatureGeom.hpp"

class GlSphereView;

class GeoEventLayer
: public psc::geo::GeoEventListener
{
public:
    GeoEventLayer(GlSphereView* glSphereView);
    explicit GeoEventLayer(const GeoEventLayer& other) = delete;
    virtual ~GeoEventLayer() = default;
    void notifyGeoEvents(psc::geo::EventType eventType, const std::vector<psc::geo::PtrFeature>& feats) override;
    void notifyGeoError(psc::geo::EventType eventType, const std::string& error) override;
    bool setGeoEvents(const Glib::ustring& service, int updateSeconds, int pastHours, int minMagnitude);
    void updateGeoFeatGeom(const std::vector<psc::geo::PtrFeature>& geoFeatures, bool additional);
    void checkUpdate();
    void showInfo(const psc::gl::aptrGeom2& selected);
    void setAllVisible(bool visible) {
        for (auto& geoFeat : m_geoFeatureGeoms) {
            if (auto lGeoFeat = geoFeat.lease()) {
                lGeoFeat->setVisible(visible);
            }
        }
    }
    void  notifySubscription(const std::string& error, int status, psc::geo::EventType eventType, const std::vector<psc::geo::PtrFeature>& features);

protected:
    void startQuery();
    double estimatedSphereDistance(const GeoCoordinate& cord1,
                    const GeoCoordinate& cord2);
    void clearListener();
    std::set<Glib::ustring> buildEventIdSet(const std::vector<psc::geo::PtrFeature>& geoFeatures);
    void checkExistingGeom(std::set<Glib::ustring>& insertCodes, bool additional);
    void createAddedGeom(std::set<Glib::ustring>& insertCodes
                        , const std::vector<psc::geo::PtrFeature>& geoFeatures);

    static constexpr auto EARTH_RADIUS_M{(6378137.0 + 6356752.3) / 2.0};  // avg eqator+polar
    static constexpr auto M_TO_KM{1000.0};
private:
    GlSphereView* m_glSphereView;
    psc::geo::PtrGeoEventsConfig m_eventsConfig;
    std::vector<psc::mem::active_ptr<GeoFeatureGeom>> m_geoFeatureGeoms;
    bool m_queryStarted{};
    bool m_queryDefered{};
    sigc::connection m_connect;
};
