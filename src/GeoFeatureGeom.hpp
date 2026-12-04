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


#include <Geom2.hpp>
#include <GeoJson2.hpp>
#include <active_ptr.hpp>

class MarkContext;
class TextContext;

#pragma once

class GeoFeatureGeom
: public psc::gl::Geom2 {
public:
    GeoFeatureGeom(MarkContext *markContext);
    //explicit GeoFeatureGeom(const GeoFeatureGeom& other) = delete;
    virtual ~GeoFeatureGeom() = default;

    psc::gl::aptrText2 createText(TextContext* textContext
        , const psc::gl::ptrFont2& font
        , const Glib::ustring& code
        , const psc::geo::PtrFeature& geoFeat);
    static constexpr auto EVENT_MARK_SEGMENTS{12};
    static constexpr auto EVENT_MARK_RADIUS{1.0};
    static constexpr auto MAG_SIZE_FACTOR{5.0f};    // 5+ will be red, and a diameter of one lon/lat

    psc::gl::aptrText2  getText();
    static psc::mem::active_ptr<GeoFeatureGeom> create(MarkContext *markContext, const psc::geo::PtrFeature& geoFeat);
private:
    psc::gl::aptrText2 m_text;
};

using PtrGeoFeatureGeom = psc::mem::active_ptr<GeoFeatureGeom>;