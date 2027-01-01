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
#include <iomanip>
#include <MarkContext.hpp>
#include <TextContext.hpp>
#include <cmath>
#include <glm/glm.hpp>
#define GLM_ENABLE_EXPERIMENTAL
#include <glm/gtx/euler_angles.hpp> // eulerAngleYXZ

#include "GeoFeatureGeom.hpp"
#include "GlSphereView.hpp"
#include "TimezoneInfo.hpp"


GeoFeatureGeom::StarShape GeoFeatureGeom::m_star;


GeoFeatureGeom::GeoFeatureGeom(MarkContext *markContext, const psc::geo::PtrFeature& geoFeat)
: psc::gl::Geom2(GL_LINES, markContext)
, m_geoFeat{geoFeat}
{
}

GeoFeatureGeom::~GeoFeatureGeom()
{
    m_text.resetAll();
}

void
GeoFeatureGeom::setText(const psc::gl::aptrText2& text)
{
    m_text = text;
}

Glib::DateTime
GeoFeatureGeom::getDateTime(const psc::geo::PtrGeoEventsConfig& eventsConfig)
{
    auto props = m_geoFeat->getProperties();
    return eventsConfig->getDateTime(props);
}

void
GeoFeatureGeom::setVisible(bool visible)
{
    // adapted Version set just child elements
    for (auto& geo : geometries) {
        if (auto lgeo = geo.lease()) {
            lgeo->setVisible(visible);
        }
    }
    if (auto ltext = m_text.lease()) {
        ltext->setVisible(visible);
    }
}


Glib::ustring
GeoFeatureGeom::getLabel(const std::shared_ptr<psc::geo::Properties>& props, const Glib::ustring& code)
{
    auto mag = props->getDouble(psc::geo::GeoEventsConfig::PROP_MAGNITUDE);
    return Glib::ustring::sprintf("%.1lf %s", mag, code);
}


#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wunused-function"
static void
showMat(glm::mat4 &proj, const char* info)
{
    std::cout << info << " ----------" << "\n";
    for (int y = 0; y < 4; ++y) {
        std::cout << std::fixed << std::setprecision(3) << std::setw(8)
                  << (proj[0][y]) << "|" << (proj[1][y]) << "|" << (proj[2][y]) << "|" << (proj[3][y])
                  << std::endl;
    }
}

static std::string
showVec(glm::vec3 &proj)    // , const char* info
{
    //std::cout << info << " ----------" << "\n";
    return std::format("{:.3f}|{:.3f}|{:.3f}", proj.x, proj.y, proj.z);
    //std::cout << std::fixed << std::setprecision(3) << std::setw(8)
    //          << proj.x << "|" << proj.y << "|" << proj.z
    //          << std::endl;
}
#pragma GCC diagnostic pop

psc::mem::active_ptr<GeoFeatureGeom>
GeoFeatureGeom::create(
      MarkContext *markContext
    , const psc::geo::PtrFeature& geoFeat
    , TextContext* textContext
    , const std::shared_ptr<psc::gl::Font2>& font
    , const psc::geo::PtrGeoEventsConfig& eventsConfig)
{
    auto aptr = psc::mem::make_active<GeoFeatureGeom>(markContext, geoFeat);
    auto props = geoFeat->getProperties();
    auto code = eventsConfig->getId(props);
    auto geom = geoFeat->getGeometry();
    auto pnt = std::dynamic_pointer_cast<psc::geo::Point>(geom);
    if (pnt) {
        if (auto lAddingGeom = aptr.lease()) {
            auto mag = static_cast<float>(props->getDouble(psc::geo::GeoEventsConfig::PROP_MAGNITUDE));
            auto magScale = mag / MAG_SIZE_FACTOR;
            lAddingGeom->setMarkable(true);
            Color markCol(std::lerp(0.0f, 1.0f, std::min(magScale, 1.0f))    // red
                    , std::lerp(1.0f, 0.0f, std::max(1.0f - magScale, 0.0f)) // green
                    , 0.0f);                             // blue
            auto coord = pnt->getCoordinate();
            //std::cout << "lon " << coord.getLongitude()
            //          << " lat " << coord.getLatitude()
            //          << " info " << eventsConfig->getInfo(props) << std::endl;
            glm::mat4 rotation = glm::eulerAngleYX(
                static_cast<float>(glm::radians(Tz::lon2Sphere(coord.getLongitude())))
                , static_cast<float>(glm::radians(-coord.getLatitude())));
            //showMat(rotation, "rotation");
            auto v = Tz::geo2Vect(coord.getLongitude(), coord.getLatitude());
            Position center = v * (GlSphereView::EARTH_RADIUS + ABOVE_SURFACE);
            lAddingGeom->setPosition(center);
            Position s{};   // create circular mark, aligned to sphere, prefer extra transform to make points appear in same plane (less sin+cos)
            m_star.create(EVENT_MARK_RADIUS * magScale, [&](size_t i, float x, float y) {
                auto p4 = rotation * glm::vec4{x, y, 0.0f, 1.0f};
                auto e = glm::vec3{p4} / p4.w;
                if (i > 0) {
                    lAddingGeom->addLine(s, e, markCol);
                }
                s = e;
            });
            auto line = psc::mem::make_active<psc::gl::Geom2>(GL_LINES, markContext);
            s = Position{}; // since this is used as sub geometry, use position relative of mark
            auto e = v * PIN_LENGTH;
            if (auto lline = line.lease()) {
                lline->addLine(s, e, markCol);
                lline->create_vao();
                lline->setVisible(false);
                lline->setMarkable(false);
            }
            lAddingGeom->addGeometry(line);
            auto text = psc::mem::make_active<psc::gl::Text2>(GL_TRIANGLES, textContext, font);
            if (auto ltext = text.lease()) {
                e = v * (GlSphereView::EARTH_RADIUS + PIN_LENGTH);
                ltext->setPosition(e);
                ltext->setScale(0.03f);
                Rotational rot(Tz::lon2Sphere(coord.getLongitude()), 0.0f, 0.0f);
                ltext->setRotation(rot);
                ltext->setText(getLabel(props, code));
                ltext->setVisible(false);
                ltext->setMarkable(false);
            }
            textContext->addGeometry(text);
            lAddingGeom->setText(text);
        }
    }
    return aptr;
}
