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
#include "TextContext.hpp"

#include "GeoFeatureGeom.hpp"
#include "GlSphereView.hpp"
#include "TimezoneInfo.hpp"

GeoFeatureGeom::GeoFeatureGeom(MarkContext *markContext, const psc::geo::PtrFeature& geoFeat)
: psc::gl::Geom2(GL_LINES, markContext)
, m_geoFeat{geoFeat}
{
}


psc::gl::aptrText2
GeoFeatureGeom::createText(TextContext* textContext
        , const std::shared_ptr<psc::gl::Font2>& font
        , const Glib::ustring& code)
{
    m_text = psc::mem::make_active<psc::gl::Text2>(GL_TRIANGLES, textContext, font);
    auto props = m_geoFeat->getProperties();
    auto geom = m_geoFeat->getGeometry();
    auto pnt = std::dynamic_pointer_cast<psc::geo::Point>(geom);
    if (pnt) {
        auto coord = pnt->getCoordinate();
        if (auto ltext = m_text.lease()) {
            auto s = (Tz::geo2Vect(coord.getLongitude() , coord.getLatitude() ) * (GlSphereView::EARTH_RADIUS + 1.0f));
            ltext->setPosition(s);
            ltext->setScale(0.025f);
            Rotational rot(Tz::lon2Sphere(coord.getLongitude()), 0.0f, 0.0f);
            ltext->setRotation(rot);
            ltext->setText(getLabel(props, code));
        }
        textContext->addGeometry(m_text);
    }
    return m_text;
}

Glib::ustring
GeoFeatureGeom::getLabel(const std::shared_ptr<psc::geo::Properties>& props, const Glib::ustring& code)
{
    auto mag = props->getDouble(psc::geo::GeoEventsConfig::PROP_MAGNITUDE);
    return Glib::ustring::sprintf("%.1lf %s", mag, code);
}

psc::mem::active_ptr<GeoFeatureGeom>
GeoFeatureGeom::create(MarkContext *markContext, const psc::geo::PtrFeature& geoFeat)
{
    auto aptr = psc::mem::make_active<GeoFeatureGeom>(markContext, geoFeat);
    auto props = geoFeat->getProperties();
    auto geom = geoFeat->getGeometry();
    auto pnt = std::dynamic_pointer_cast<psc::geo::Point>(geom);
    if (pnt) {
        if (auto lAddingGeom = aptr.lease()) {
            auto mag = static_cast<float>(props->getDouble(psc::geo::GeoEventsConfig::PROP_MAGNITUDE));
            auto magScale = mag / MAG_SIZE_FACTOR;
            lAddingGeom->setMarkable(true);
            Color markCol(std::min(magScale, 1.0f)    // red
                    , std::max(1.0f - magScale, 0.0f) // green
                    , 0.0f);                             // blue
            auto coord = pnt->getCoordinate();
            Position s{};
            for (int i = 0; i <= EVENT_MARK_SEGMENTS; ++i) {   // create circular mark, aligned to sphere
                auto rad = psc::con::Num::PImul2 * static_cast<float>(i) / static_cast<float>(EVENT_MARK_SEGMENTS);
                auto x = std::sin(rad) * EVENT_MARK_RADIUS * magScale;
                auto y = std::cos(rad) * EVENT_MARK_RADIUS * magScale;
                Position e(Tz::geo2Vect(coord.getLongitude() + x, coord.getLatitude() + y) * (GlSphereView::EARTH_RADIUS + 0.1f));
                if (i > 0) {
                    lAddingGeom->addLine(s, e, markCol);
                }
                s = e;
            }
        }
    }
    return aptr;
}

psc::gl::aptrText2
GeoFeatureGeom::getText()
{
    return m_text;
}