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
#include <cmath>

#include "GeoFeatureGeom.hpp"
#include "GlSphereView.hpp"
#include "TimezoneInfo.hpp"

Circle<float,12> GeoFeatureGeom::m_circle;

template<typename T,size_t N>
Circle<T,N>::Circle()
{   // use precalculated values
    for (size_t i = 0; i < N; ++i) {
        auto rad = psc::con::Num::PImul2 * static_cast<T>(i) / static_cast<T>(N);
        m_x[i] = std::cos(rad);
        m_y[i] = std::sin(rad);
    }
}

template<typename T,size_t N>
T
Circle<T,N>::getX(size_t i) const
{
    return m_x[i % N];
}

template<typename T,size_t N>
T
Circle<T,N>::getY(size_t i) const
{
    return m_y[i % N];
}

template<typename T,size_t N>
void
Circle<T,N>::create(T r, std::function<void(size_t i, T x, T y)> funct) const
{
    for (size_t i = 0; i <= N; ++i) {
        funct(i, getX(i) * r, getY(i) * r);
    }
}

GeoFeatureGeom::GeoFeatureGeom(MarkContext *markContext, const psc::geo::PtrFeature& geoFeat)
: psc::gl::Geom2(GL_LINES, markContext)
, m_geoFeat{geoFeat}
{
}

void
GeoFeatureGeom::setText(const psc::gl::aptrText2& text)
{
    m_text = text;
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

psc::mem::active_ptr<GeoFeatureGeom>
GeoFeatureGeom::create(
      MarkContext *markContext
    , const psc::geo::PtrFeature& geoFeat
    , TextContext* textContext
    , const std::shared_ptr<psc::gl::Font2>& font
    , const Glib::ustring& code)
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
            Color markCol(std::lerp(0.0f, 1.0f, std::min(magScale, 1.0f))    // red
                    , std::lerp(1.0f, 0.0f, std::max(1.0f - magScale, 0.0f)) // green
                    , 0.0f);                             // blue
            auto coord = pnt->getCoordinate();
            Position s{};   // create circular mark, aligned to sphere
            m_circle.create(EVENT_MARK_RADIUS * magScale, [&](size_t i, float x, float y) {
                Position e(Tz::geo2Vect(coord.getLongitude() + x, coord.getLatitude() + y) * (GlSphereView::EARTH_RADIUS + ABOVE_SURFACE));
                if (i > 0) {
                    lAddingGeom->addLine(s, e, markCol);
                }
                s = e;
            });
            auto line = psc::mem::make_active<psc::gl::Geom2>(GL_LINES, markContext);
            markContext->addGeometry(line);
            auto v = Tz::geo2Vect(coord.getLongitude(), coord.getLatitude());
            s = v * (GlSphereView::EARTH_RADIUS + ABOVE_SURFACE);
            auto e = v * (GlSphereView::EARTH_RADIUS + PIN_LENGTH);
            if (auto lline = line.lease()) {
                lline->addLine(s, e, markCol);
                lline->create_vao();
                lline->setVisible(false);
                lline->setMarkable(false);
            }
            lAddingGeom->addGeometry(line);
            auto text = psc::mem::make_active<psc::gl::Text2>(GL_TRIANGLES, textContext, font);
            if (auto ltext = text.lease()) {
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
