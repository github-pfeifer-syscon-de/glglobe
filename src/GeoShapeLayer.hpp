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

#include <glibmm.h>
#include <giomm.h>
#include <Geom2.hpp>

class GlSphereView;

class GeoShapeLayer {
public:
    GeoShapeLayer(GlSphereView* glSphereView);
    explicit GeoShapeLayer(const GeoShapeLayer& other) = delete;
    virtual ~GeoShapeLayer() = default;

    bool setGeoJsonFile(const std::string& file);
    // as we have no Gis, so limit the complexity of usable files
    static constexpr goffset GEO_FILE_SIZE_LIMIT{200*1024};

private:
    GlSphereView* m_glSphereView;
    psc::gl::aptrGeom2 geoJsonGeom;
};
