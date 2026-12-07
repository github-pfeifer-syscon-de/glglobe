/* -*- Mode: c++; indent-tabs-mode: t; c-basic-offset: 4; tab-width: 4; coding: utf-8; -*-  */
/*
 * Copyright (C) 2018 rpf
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
#include <glibmm.h>
#include <string>
#include <locale>
#include <memory>
#include <Log.hpp>
#include <Geom2.hpp>
#include <Text2.hpp>
#include <Matrix.hpp>
#include <TextContext.hpp>
#include <Font2.hpp>
#include <NaviGlArea.hpp>
#include <Scene.hpp>
#include <WeatherConfigGrid.hpp>
#include <MarkContext.hpp>
#include <GeoEvents.hpp>

#include "SphereContext.hpp"
#include "MoonContext.hpp"
#include "Config.hpp"
#include "Weather.hpp"


class ConfigDialog;
class SphereGlArea;
class GlGlobeWindow;
class GeoFeatureGeom;
class TimezoneLayer;
class GeoShapeLayer;
class GeoEventLayer;
class WeatherLayer;

class GlSphereView
: public Scene
, public BaseConfigListener
{
public:
    GlSphereView(const std::shared_ptr<Config>& config, Glib::StdStringView exec, GlGlobeWindow* glGlobeWindow);
    virtual ~GlSphereView();
    Matrix getLookAt(Vector &position, Vector &direction, Vector &up) override;
    Position getIntialPosition() override;
    Rotational getInitalAngleDegree() override;
    float getZFar() override;

    gboolean init_shaders(Glib::Error &error) override;
    void init(Gtk::GLArea *glArea) override;
    void unrealize() override;
    void draw(Gtk::GLArea *glArea, Matrix &proj, Matrix &view) override;
    Glib::ustring customize_time(Glib::ustring prepared);
    psc::gl::aptrGeom2 on_click_select(GdkEventButton* event, float mx, float my) override;
    std::shared_ptr<WeatherConfig> get_config() {
        return m_config;
    }
    SphereGlArea* getNaviGlArea() {
        return m_naviGlArea;
    }
    MarkContext* getMarkContext() {
        return m_markContext;
    }
    std::shared_ptr<GeoShapeLayer> getGeoShapeLayer() {
        return m_geoShapeLayer;
    }
    TextContext* getEarthTextContext() {
        return m_earthTextContext;
    }
    psc::gl::ptrFont2 getFont() {
        return m_font;
    }
    std::shared_ptr<GeoEventLayer> getGeoEventLayer() {
        return m_geoEventLayer;
    }
    std::shared_ptr<WeatherLayer> getWeatherLayer() {
        return m_weatherLayer;
    }
    std::shared_ptr<psc::log::Log> getLog() {
        return m_log;
    }
    std::shared_ptr<Weather> get_weather() override;
    void request_weather_product() override;
    std::shared_ptr<Weather> refresh_weather_service() override;
    void pos_update();
    void lon_changed(Gtk::SpinButton* lon_spin);
    void lat_changed(Gtk::SpinButton* lat_spin);
    void setDayTextureFile(std::string &dayTex);
    void setNightTextureFile(std::string &nightTex);
    void ambient_changed(Gtk::Scale* ambient);
    void diffuse_changed(Gtk::Scale* diffuse);
    void specular_changed(Gtk::Scale* specular);
    void specular_power_changed(Gtk::Scale* specular_pow);
    void twilight_changed(Gtk::Scale* twilight);
    void distance_changed(Gtk::Scale* distance);
    void debug_changed(Gtk::CheckButton* debug);
    void time_format_changed(Gtk::Entry *time_format);
    //GeoDb *getGeoDb();
    bool on_motion_notify_event(GdkEventMotion* event, float mx, float my) override;
    void weather_transparency_changed(Gtk::Scale *weather_transparency);
    void showMessage(const std::string& msg, Gtk::MessageType msgType = Gtk::MessageType::MESSAGE_INFO);
    static constexpr auto EARTH_RADIUS{30.0f};
    std::string findFile(const std::string& name);
    void closeConfigDlg() override;
    void save_config() override;
    void on_action_preferences() override;  // reopen config
protected:
    Gdk::EventMask getAddEventMask() override;
    double julianDate();
    void calcuateEarthLight();
    void calcuateMoonLight();
    gboolean init_moon_shaders(Glib::Error &error);
    gboolean init_earth_shaders(Glib::Error &error);
private:
    std::shared_ptr<Config> m_config;
    Glib::StdStringView m_exec;
    Rotational get_rotation();
    SphereContext *m_earthContext{};
    TextContext *m_textContext{};         // fixed titme display
    TextContext *m_earthTextContext{};    //  text moving with earth (avoid duplicat display)
    SphereGlArea *m_naviGlArea;
    Matrix m_fixView;
    psc::gl::aptrGeom2 m_earth;
    psc::gl::aptrTex2 m_dayTex;
    psc::gl::aptrTex2 m_nightTex;
    psc::gl::aptrTex2 m_normalMapTex;
    psc::gl::aptrTex2 m_speculatMapTex;
    psc::gl::ptrFont2 m_font;
    sigc::connection m_timer;               // Timer for regular updates
    Vector m_light;
    float m_earth_declination_deg;
    void updateTimer();
    Glib::ustring hm(const double& timeM);
    void calcuateLight();
    gboolean view_update();
    psc::gl::aptrText2 m_text;
    psc::gl::aptrGeom2 debugGeom;
    std::shared_ptr<TimezoneLayer> m_timezoneLayer;
    std::shared_ptr<GeoShapeLayer> m_geoShapeLayer;
    std::shared_ptr<GeoEventLayer> m_geoEventLayer;
    std::shared_ptr<WeatherLayer> m_weatherLayer;
    MarkContext *m_markContext;
    double m_sunRise;
    double m_sunSet;
    MoonContext *m_moonContext;
    psc::gl::aptrGeom2 m_moon;
    psc::gl::aptrTex2 m_moonTex;
    Vector m_moonLight;

    // offs moon to display on single canvas
    static constexpr auto MOON_XOFFS{30.0f};
    static constexpr auto MOON_VIEW_DIST{70.0f};
    static constexpr auto EARTH_OFFS{-20.0f};
    static constexpr auto EARTH_DIST_CENTER{50.0f};

    std::shared_ptr<psc::log::Log> m_log;
    GlGlobeWindow* m_glGlobeWindow;
};

struct RESOURCE {
    static constexpr const char * const PREFIX = "/de/pfeifer_syscon/glglobe/";

    static std::string resource(const char *file);
};
