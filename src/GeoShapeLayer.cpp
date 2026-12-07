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

#include <psc_i18n.hpp>
#include "GeoJson.hpp"

#include "GeoShapeLayer.hpp"
#include "GeoJsonGeometryHandler.hpp"
#include "GlSphereView.hpp"
#include "SphereGlArea.hpp"

GeoShapeLayer::GeoShapeLayer(GlSphereView* glSphereView)
: m_glSphereView{glSphereView}
{
}

bool
GeoShapeLayer::setGeoJsonFile(const std::string& file)
{
    bool ret = false;
    if (!file.empty()) {
        auto f = Gio::File::create_for_path(file);
        if (!f->query_exists()) {
            auto msg = psc::fmt::vformat(
                _("The requested file {} does not exist.")
                , psc::fmt::make_format_args(file));
            m_glSphereView->showMessage(msg);
        }
        else {
            auto cancel = Gio::Cancellable::create();
            auto attr = f->query_info(cancel, "standard::*");
            if (attr->get_size() > GEO_FILE_SIZE_LIMIT) {
                auto size = attr->get_size();
                auto msg = psc::fmt::vformat(
                    _("The requested file {} exceeds the size limit {} with {}.")
                        , psc::fmt::make_format_args(file, GEO_FILE_SIZE_LIMIT, size));
                m_glSphereView->showMessage(msg);
            }
            else {
                m_glSphereView->getNaviGlArea()->make_current();
                geoJsonGeom = psc::mem::make_active<psc::gl::Geom2>(GL_LINES, m_glSphereView->getMarkContext());
                m_glSphereView->getMarkContext()->addGeometry(geoJsonGeom);
                if (auto lgeoJson = geoJsonGeom.lease()) {
                    lgeoJson->setMarkable(false);
                    try {
                        Color color(0.6f, 0.6f, 0.6f);
                        GeoJsonGeometryHandler handler(geoJsonGeom, color, GlSphereView::EARTH_RADIUS + 0.01);
                        GeoJson geoJson;
                        geoJson.read(file, &handler);
                        lgeoJson->create_vao();
                        ret = true;
                    }
                    catch (const JsonException& ex) {
                        auto err = ex.what();
                        auto msg = psc::fmt::vformat(
                                        _("Error {} loading json-file {}")
                                        , psc::fmt::make_format_args(err, file));
                        m_glSphereView->showMessage(msg);
                    }
                }
            }
        }
    }
    else {
        geoJsonGeom.resetAll();
    }
    m_glSphereView->getNaviGlArea()->queue_draw();
    return ret;
}

