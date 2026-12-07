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

#include <gtkmm.h>
#include <Geom2.hpp>
#include <memory>
#include <Weather.hpp>


class GlSphereView;
class Config;

class WeatherLayer
: public WeatherConsumer
{
public:
    WeatherLayer(GlSphereView* glSphereView, const std::shared_ptr<Config>& config);
    explicit WeatherLayer(const WeatherLayer& other) = delete;
    virtual ~WeatherLayer() = default;

    void weather_image_notify(WeatherImageRequest& request) override;
    int get_weather_image_size() override;

    std::shared_ptr<Weather> get_weather() {
        return m_weather;
    }
    void checkProduct();
    Glib::ustring getLatest();
    psc::gl::aptrTex2 getWeatherTex() {
        return m_weatherTex;
    }
    std::shared_ptr<Weather> refresh_weather_service();
    void request_weather_product();
    void update_weather_tex();
protected:
    void color_to_alpha(Glib::RefPtr<Gdk::Pixbuf> pix);

private:
    GlSphereView* m_glSphereView;
    std::shared_ptr<Config> m_config;
    psc::gl::aptrTex2 m_weatherTex;
    std::shared_ptr<Weather> m_weather;
    Glib::RefPtr<Gdk::Pixbuf> m_weather_pix;

};
