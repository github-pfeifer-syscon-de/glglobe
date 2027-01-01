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
#include <GeoEvents.hpp>
#include <Text2.hpp>

class MarkContext;
class TextContext;

#pragma once


// circle generator with give numbers of edges
template<typename T, size_t N>
class Circle
{
public:
    Circle() {// use precalculated values
        for (size_t i = 0; i < N; ++i) {
            auto rad = psc::con::Num::PImul2 * static_cast<T>(i) / static_cast<T>(N);
            m_x[i] = std::cos(rad);
            m_y[i] = std::sin(rad);
        }
    }
    ~Circle() = default;

    T getX(size_t i) const {
        return m_x[i % N];
    }
    T getY(size_t i) const {
        return m_y[i % N];
    }

    size_t getN() const {
        return N;
    }
    void create(T r, std::function<void(size_t i, T x, T y)> funct) const{
        for (size_t i = 0; i <= N; ++i) {
            funct(i, getX(i) * r, getY(i) * r);
        }
    }

protected:
    std::array<T, N> m_x;
    std::array<T, N> m_y;
};


template<typename T, size_t N, T... args>
class Star
: public Circle<T, N>
{
public:
    Star()
    : Circle<T,N>()
    {
    }
    ~Star() = default;

    void create(T r, std::function<void(size_t i, T x, T y)> funct) const {
        for (size_t i = 0; i <= N; ++i) {
            T d = r * (i % (sizeof ...(args) + 1) == 0
                ? static_cast<T>(1.0)
                : m_stops[i % (sizeof ...(args))]);
            funct(i, Star::getX(i) * d, Star::getY(i) * d);
        }
    }
protected:
    const std::array<T, sizeof...(args)> m_stops{args...};
};


class GeoFeatureGeom
: public psc::gl::Geom2 {
public:
    GeoFeatureGeom(MarkContext *markContext, const psc::geo::PtrFeature& geoFeat);
    explicit GeoFeatureGeom(const GeoFeatureGeom& other) = delete;
    virtual ~GeoFeatureGeom();

    static constexpr auto EVENT_MARK_RADIUS{1.0};
    static constexpr auto MAG_SIZE_FACTOR{5.0f};    // 5+ will be red, and a diameter of one lon/lat
    static constexpr auto ABOVE_SURFACE{0.05f};
    static constexpr auto PIN_LENGTH{3.0f};
    static Glib::ustring getLabel(const std::shared_ptr<psc::geo::Properties>& props, const Glib::ustring& code);
    void setText(const psc::gl::aptrText2& text);
    static psc::mem::active_ptr<GeoFeatureGeom> create(
        MarkContext *markContext
        , const psc::geo::PtrFeature& geoFeat
        , TextContext* textContext
        , const std::shared_ptr<psc::gl::Font2>& font
        , const psc::geo::PtrGeoEventsConfig& config);
    psc::geo::PtrFeature getFeature() {
        return m_geoFeat;
    }
    void setVisible(bool visible) override;
    psc::gl::aptrText2 getText() {
        return m_text;
    }
    Glib::DateTime getDateTime(const psc::geo::PtrGeoEventsConfig& eventsConfig);
    double getDistance() {
        return m_distance;
    }
    void setDistance(double distance) {
        m_distance = distance;
    }
protected:
    // ratio ~0.5 makes it look like winter
    using StarShape = Star<float,12,0.7f>;
    static StarShape m_star;   // with c++26 this may be constexprionable
    double m_distance{};
private:
    psc::gl::aptrText2 m_text;
    psc::geo::PtrFeature m_geoFeat;
};

using PtrGeoFeatureGeom = psc::mem::active_ptr<GeoFeatureGeom>;