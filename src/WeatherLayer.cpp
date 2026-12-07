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

#include "WeatherLayer.hpp"
#include "Config.hpp"
#include "GlSphereView.hpp"
#include "SphereGlArea.hpp"

WeatherLayer::WeatherLayer(GlSphereView* glSphereView, const std::shared_ptr<Config>& config)
: m_glSphereView{glSphereView}
, m_config{config}
{
    m_weather_pix = Gdk::Pixbuf::create(Gdk::COLORSPACE_RGB, true, 8, get_weather_image_size(), get_weather_image_size());
    m_weather_pix->fill(0x00);  // transp. black
    m_weatherTex = psc::mem::make_active<psc::gl::Tex2>();
    if (auto lweatherTex = m_weatherTex.lease()) {
        lweatherTex->create(m_weather_pix);
    }
    refresh_weather_service();
}

void
WeatherLayer::checkProduct()
{
    if (m_weather) {
        auto productId = m_config->getWeatherProductId();
        m_weather->check_product(productId);
    }
}

Glib::ustring
WeatherLayer::getLatest() {
    Glib::ustring info;
    if (m_weather) {
        auto prod = m_weather->find_product(m_config->getWeatherProductId());
        if (prod) {
            Glib::DateTime dateTime;
            if (prod->latest(dateTime)) {
                info = dateTime.format("%R");
            }
        }
    }
    return info;
}

std::shared_ptr<Weather>
WeatherLayer::refresh_weather_service()
{
    Glib::ustring serviceId = m_config->getWeatherServiceId();
#ifdef CONFIG_DEBUG
    std::cout << std::source_location::current()
              << " serviceId " << serviceId << std::endl;
#endif
    auto log =m_glSphereView->getLog();
    log->log(psc::log::Level::Info, [&] {
        return psc::fmt::format("refresh serviceId {}", serviceId);
    });
    m_weather.reset();
    auto serviceConf = m_config->getActiveWebMapServiceConf();
    if (serviceConf) {
        m_weather = m_config->getService(this, serviceConf);
    }
    if (m_weather) {
        m_weather->setLog(log);
        m_weather->signal_products_completed().connect(
            sigc::mem_fun(*this, &WeatherLayer::request_weather_product));
        m_weather->capabilities();
    }
    request_weather_product();  // will clear weather view in any case
    return m_weather;
}

void
WeatherLayer::request_weather_product()
{
    auto weatherProductId = m_config->getWeatherProductId();
    m_glSphereView->getLog()->log(psc::log::Level::Info, [&] {
        return psc::fmt::format("request weather_product {}", weatherProductId);
    });
    m_weather_pix->fill(0x0);    // indicate something is going on by setting transp. black
    update_weather_tex();
    if (!weatherProductId.empty() && m_weather) {
        m_weather->request(weatherProductId);
    }
}

int
WeatherLayer::get_weather_image_size()
{
    return m_config->getWeatherImageSize();
}

/**
 *  with the original images alpha just on and off
 *   this function would allow some content sensitivity
 */
void
WeatherLayer::color_to_alpha(Glib::RefPtr<Gdk::Pixbuf> pix)
{
    if (pix->get_n_channels() == 4) {
        float weatherTransp = (float)m_config->getWeatherTransparency();
        int pixwidth = pix->get_width();    // these will fit into our texture as we created it to fit
        int pixheight = pix->get_height();
        auto pixdata = pix->get_pixels();
        int rowstride = pix->get_rowstride();
        int n_channels = pix->get_n_channels();
        for (int yp = 0; yp < pixheight; ++yp) {
            guchar *p = pixdata + yp * rowstride;   // doing this once per row will be sufficient
            for (int xp = 0; xp < pixwidth; ++xp) {
                // The pixel we wish to modify
                //guchar *p = pixdata + yp * rowstride + xp * n_channels;
                // check byte order ???
                guint alpha = std::max(std::max(p[0], p[1]), p[2]);
                p[3] = (guint8)std::min((guint)(alpha * weatherTransp), 0xffu);  // alpha mask white = opaque, black = transparent
                p += n_channels;
            }
        }
    }
    else {
        std::cout << std::source_location::current()
                  << " try to change alpha on pixmap without alpha!!!" << std::endl;
    }
}

void
WeatherLayer::update_weather_tex()
{
    auto naviGlArea = m_glSphereView->getNaviGlArea();
    naviGlArea->make_current();   // context for gl calls
    if (auto lweatherTex = m_weatherTex.lease()) {
        lweatherTex->create(m_weather_pix);
    }
    naviGlArea->queue_draw();     // refresh
}

void
WeatherLayer::weather_image_notify(WeatherImageRequest& request)
{
    auto log = m_glSphereView->getLog();
    if (m_weather_pix) {
        Glib::RefPtr<Gdk::Pixbuf> pix = request.get_pixbuf();
        if (pix) {
            // modify alpha it the provided alpha isn't what you like
            //color_to_alpha(pix);
            //std::cout << Weather::dump(pixdata, 64u) << std::endl;
            // copy to dest
            log->log(psc::log::Level::Info, [&] {
                return psc::fmt::format("weather_image_notify width {} height {} n_chan {} sampl {}", pix->get_width(), pix->get_height(), pix->get_n_channels(), pix->get_bits_per_sample());
            });
            request.mapping(pix, m_weather_pix);
            update_weather_tex();
        }
        else {
            log->warn("notify no pixbuf from request");
        }
    }
    else {
        log->warn("notify no weather pixbuf");
    }
}
