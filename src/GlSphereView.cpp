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
#include "GenericGlmCompat.hpp"

#include <iostream>
#include <cstdlib>
#include <iomanip>
#include <fstream>
#include <gtkmm.h>
#include <set>
#include <GenericGlmCompat.hpp>
#include <list>
#include <stdlib.h>
#include <cmath>
#define GLM_ENABLE_EXPERIMENTAL
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtx/transform.hpp>
#include <glm/trigonometric.hpp>  //radians
#include <RealEarth.hpp>
#include <WebMapService.hpp>
#include <StringUtils.hpp>
#include <psc_i18n.hpp>
#include <psc_format.hpp>
#include <psc_Files.hpp>

#include "ConfigDialog.hpp"
#include "TimezoneLayer.hpp"
#include "GeoEventLayer.hpp"
#include "GeoShapeLayer.hpp"
#include "WeatherLayer.hpp"
#include "GlGlobeWindow.hpp"
#include "GlSphereView.hpp"
#include "Moon.hpp"
#include "SphereGlArea.hpp"
#include "SunSet.hpp"

GlSphereView::GlSphereView(
      const std::shared_ptr<Config>& config
    , Glib::StdStringView exec
    , GlGlobeWindow* glGlobeWindow)
: Scene()
, m_config{config}
, m_exec{exec}
, m_fixView{1.0f}
, m_light()
, m_earth_declination_deg{0.0}
, m_markContext{nullptr}
, m_sunRise{0.0}
, m_sunSet{0.0}
, m_moonContext{nullptr}
, m_log{psc::log::Log::create("glglobe")}
, m_glGlobeWindow{glGlobeWindow}
{
    m_log->setLevel(psc::log::Log::getLevel(m_config->getLogLevel()));
}

GlSphereView::~GlSphereView()
{
    m_log->close();
}

float
GlSphereView::getZFar()
{
    return 300.0f;
}

Position
GlSphereView::getIntialPosition()
{
    return Position(0.0f, 0.0f, 70.0f);
}

Rotational
GlSphereView::getInitalAngleDegree()
{
    return Rotational(0.0f, 0.0f, 0.0f);    // doesn't count earth has a separate view lat/lon
}

Matrix
GlSphereView::getLookAt(Vector &view, Vector &direction, Vector &up)
{
    //Vector pEarth = m_earth->getPosition();
    // we want a orbiting view
    return glm::lookAt(
        glm::length(view) * direction,           // Camera is here
        Vector(0.0f, 0.0f, 0.0f),       // fix view on earth
        up);
}

Gdk::EventMask
GlSphereView::getAddEventMask()
{
    return Gdk::EventMask::POINTER_MOTION_MASK;
}

void
GlSphereView::updateTimer()
{
    Glib::DateTime date = Glib::DateTime::create_now_utc();
    unsigned int ms = (60010u - (unsigned int)(date.get_seconds() * 1000u));    // try to hit next minute change, without the chance of underrun
    sigc::slot<bool> slot = sigc::mem_fun(*this, &GlSphereView::view_update);
    m_timer = Glib::signal_timeout().connect(slot, ms);
}

void
GlSphereView::calcuateLight()
{
    calcuateEarthLight();
    calcuateMoonLight();
}

void
GlSphereView::calcuateEarthLight()
{
    Glib::DateTime dateLocal = Glib::DateTime::create_now_local();
    Glib::TimeSpan timeSpan = dateLocal.get_utc_offset();
    double offsetUtcH = (double)(timeSpan) / (1.0e6 * 3600.0); // us -> h
    //std::cout << "offsetUtcH " << offsetUtcH << std::endl;
    Glib::DateTime dateUtc = Glib::DateTime::create_now_utc();
    float t = (float)(dateUtc.get_hour() * 60 + dateUtc.get_minute()) / (24.0f * 60.0f);
    //float d = (float)dateUtc.get_day_of_year();   // approximate season
    //std::cout <<  "s: " << s << " t: " << t << std::endl;
    //std::cout <<  "dayOfYear: " << d << " utcHour: " << date.get_hour() << std::endl;
    float r =  - t * static_cast<float>(psc::con::Num::PImul2);
    // https://en.wikipedia.org/wiki/Position_of_the_Sun
    //m_earth_declination_deg = -23.44f * std::cos((2.0f * M_PI) / 365.0f * (d + t + 9.0f));
    SunSet sunSet(m_config->getLatitude(), m_config->getLongitude(), offsetUtcH);
    sunSet.setCurrentDate(dateLocal.get_year(), dateLocal.get_month(), dateLocal.get_day_of_month());
    m_earth_declination_deg = static_cast<float>(sunSet.calcSunDeclination());
    m_sunRise = sunSet.calcSunrise();
    m_sunSet = sunSet.calcSunset();
    //std::cout << "m_earth_declination_deg " << m_earth_declination_deg
    //	      << " m_sunRise " << m_sunRise
    //	      << " m_sunSet " << m_sunSet
    //	      << std::endl;
    //std::cout << "d: " << d << " incl: " << incl << std::endl;
    float x = std::sin(r);
    float y = std::tan(Rotational::deg2radians(m_earth_declination_deg));
    float z = std::cos(r);
    m_light = Vector(x, y, z);
    m_light = glm::normalize(m_light);
}

gboolean
GlSphereView::view_update()
{
    calcuateLight();    // do this only on timer updates as a sub minute precision is not needed
                        //   so we keep trigonometric functions out of rendering ...
    if (m_timezoneLayer) {
        m_timezoneLayer->updateTime();
    }
    if (m_weatherLayer) {
        m_weatherLayer->checkProduct();
    }
    if (m_geoEventLayer) {
        m_geoEventLayer->checkUpdate();
    }
    updateTimer();

    m_naviGlArea->queue_draw();
    return false;   // as we somewhat between the functions (want to stop timer, and run it once) we deny the repetition here
}

gboolean
GlSphereView::init_shaders(Glib::Error &error)
{
    gboolean ret = init_earth_shaders(error);
    if (ret) {
        ret = init_moon_shaders(error);
    }
    return ret;
}

gboolean
GlSphereView::init_earth_shaders(Glib::Error &error)
{
    gboolean ret = TRUE;
    try {
        m_earthContext = new SphereContext();
        gsize szVertex,szFragm;
        Glib::RefPtr<const Glib::Bytes> refVertex = Gio::Resource::lookup_data_global(
                                        RESOURCE::resource("sphere-vertex.glsl"));
        Glib::RefPtr<const Glib::Bytes> refFragm = Gio::Resource::lookup_data_global(
                                        RESOURCE::resource("sphere-fragment.glsl"));

	std::string vertexVersioned, fragmVersioned;
	#ifndef USE_GLES	// keep shaders compatbile, thats the main benefit of es 3.0
	vertexVersioned = "#version 330 core\n";
	fragmVersioned = "#version 330 core\n";
	#else
	vertexVersioned = "#version 300 es\n"
		"precision mediump float;\n";
	fragmVersioned = "#version 300 es\n"
		"precision mediump float;\n";
	#endif
	const char* sVertex = (const char*)refVertex->get_data(szVertex);
	vertexVersioned += sVertex;
	const char *sFragm = (const char*)refFragm->get_data(szFragm);
	fragmVersioned += sFragm;
        ret = m_earthContext->createProgram(vertexVersioned.c_str(), fragmVersioned.c_str(), error);
        // unclear the docs say something about  Glib::bytes_unref().
        //   but the Bytes doc says never do this manually...
        if (ret) {
            m_textContext = new TextContext(GL_TRIANGLES);
            ret = m_textContext->createProgram(error);
        }
        if (ret) {
            m_earthTextContext = new TextContext(GL_TRIANGLES);
            ret = m_earthTextContext->createProgram(error);
        }
        if (ret) {
            // use this for stdGL+ES
            glEnable(GL_PROGRAM_POINT_SIZE);
            m_markContext = new MarkContext();
            ret = m_markContext->createProgram(error);
        }
    }
    catch (const Glib::Error &err) {
        error = err;
        ret = FALSE;
    }
    return ret;
}

gboolean
GlSphereView::init_moon_shaders(Glib::Error &error)
{
    gboolean ret = TRUE;
    try {
        m_moonContext = new MoonContext();
        gsize szMoonVertex,szMoonFragm;
        Glib::RefPtr<const Glib::Bytes> refMoonVertex = Gio::Resource::lookup_data_global(
                                            RESOURCE::resource("moon-vertex.glsl"));
        Glib::RefPtr<const Glib::Bytes> refMoonFragm = Gio::Resource::lookup_data_global(
                                            RESOURCE::resource("moon-fragment.glsl"));
	std::string vertexVersioned, fragmVersioned;
	#ifndef USE_GLES	// keep shaders compatbile, thats the main benefit of es 3.0
	vertexVersioned = "#version 330 core\n";
	fragmVersioned = "#version 330 core\n";
	#else
	vertexVersioned = "#version 300 es\n"
		"precision mediump float;\n";
	fragmVersioned = "#version 300 es\n"
		"precision mediump float;\n";
	#endif
	const char* sVertex = (const char*)refMoonVertex->get_data(szMoonVertex);
	vertexVersioned += sVertex;
	const char *sFragm = (const char*)refMoonFragm->get_data(szMoonFragm);
	fragmVersioned += sFragm;

        ret = m_moonContext->createProgram(vertexVersioned.c_str(), fragmVersioned.c_str(), error);
  }
    catch (const Glib::Error &err) {
        error = err;
        ret = FALSE;
    }
    return ret;
}

void
GlSphereView::init(Gtk::GLArea *glArea)
{
    m_naviGlArea = (SphereGlArea *)glArea;
    m_earth = psc::mem::make_active<psc::gl::Geom2>(GL_TRIANGLES, m_earthContext);
    m_earthContext->addGeometry(m_earth);
    if (auto learth = m_earth.lease()) {
        //enable this to see normals, tangents and bitangents
        //debugGeom = m_markContext->createGeometry(GL_LINES);
        //m_earth->setDebugGeometry(debugGeom);
        learth->addSphere(EARTH_RADIUS, 32, 32);  // with simplified calculation can use more details
        psc::gl::checkError("add Sphere earth");
        learth->create_vao();
        Position p(0.0f, 0.0f, 0.0f);
        learth->setPosition(p);
        psc::gl::checkError("add createVao earth");
        //std::cout << "geo vert: " << m_earth->getNumVertex()
        //          << " idx: " << m_earth->getNumIndex()
        //          << std::endl;
        auto dayTex = m_config->getDayTextureFile();
        setDayTextureFile(dayTex);
        auto nightTex = m_config->getNightTextureFile();
        setNightTextureFile(nightTex);
        // take images from file should safe some memory
        m_normalMapTex = psc::gl::Tex2::fromFile(findFile("2k_earth_normal_map.tif"));
        m_speculatMapTex = psc::gl::Tex2::fromFile(findFile("2k_earth_specular_map.tif"));
    }
    m_font = std::make_shared<psc::gl::Font2>("sans-serif");    // Css2 name should give use some sans font
    m_text = psc::mem::make_active<psc::gl::Text2>(GL_TRIANGLES, m_textContext, m_font);
    m_textContext->addGeometry(m_text);
    if (auto ltext = m_text.lease()) {
        Position pt(0.0f, 0.0f, 10.0f);
        ltext->setScale(0.020f);
        ltext->setPosition(pt);
    }
    m_timezoneLayer = std::make_shared<TimezoneLayer>(m_config);
    m_timezoneLayer->createGeometry(m_markContext, m_earthTextContext, m_font);
    m_geoShapeLayer = std::make_shared<GeoShapeLayer>(this);
    m_geoShapeLayer->setGeoJsonFile(m_config->getGeoJsonFile());
    m_geoEventLayer = std::make_shared<GeoEventLayer>(this);
    m_geoEventLayer->setGeoEvents(m_config->getGeoEventsService(), m_config->getGeoEventsIntervalSeconds());
    m_weatherLayer = std::make_shared<WeatherLayer>(this, m_config);
    m_fixView = m_naviGlArea->getView();
    Rotational rot = get_rotation();
    m_naviGlArea->setRotation(rot);
    //m_sphere->setRotation(rot);       // just change model, but need to account sun as well
    m_naviGlArea->updateView();
    view_update();

    m_moon = psc::mem::make_active<psc::gl::Geom2>(GL_TRIANGLES, m_moonContext);
    m_moonContext->addGeometry(m_moon);
    if (auto lmoon = m_moon.lease()) {
        // with simplified calculation can use more details
        lmoon->addSphere(20.0f, 24, 24);
        psc::gl::checkError("add Sphere moon");
        lmoon->create_vao();
        Position p_moon(MOON_XOFFS, 0.0f, 0.0f);
        lmoon->setPosition(p_moon);
        Rotational rotT(180.0f, 0.0f, 0.0f);        // we build the model for look at, but now we are not using it...
        lmoon->setRotation(rotT);
        psc::gl::checkError("add createVao moon");
    }
    m_moonTex = psc::gl::Tex2::fromFile(findFile("2k_moon.jpg"));
}

void
GlSphereView::unrealize()
{
    if (m_timer.connected()) {
        m_timer.disconnect(); // No more updating
    }
    m_text.resetAll();
    m_earth.resetAll();
    m_geoEventLayer.reset();
    delete m_earthContext;
    delete m_textContext;
    delete m_earthTextContext;
    m_dayTex.resetAll();
    m_nightTex.resetAll();
    m_normalMapTex.resetAll();
    m_speculatMapTex.resetAll();
    m_weatherLayer.reset();
    debugGeom.resetAll();
    m_timezoneLayer.reset();
    delete m_markContext;
    m_geoShapeLayer.reset();
    m_moon.resetAll();
    delete m_moonContext;
    m_moonTex.resetAll();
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
static void
showVec(glm::vec3 &proj, const char* info)
{
    std::cout << info << " ----------" << "\n";
    std::cout << std::fixed << std::setprecision(3) << std::setw(8)
              << proj.x << "|" << proj.y << "|" << proj.z
              << std::endl;
}
#pragma GCC diagnostic pop


void
GlSphereView::draw(Gtk::GLArea *glArea, Matrix &projin, Matrix &view)
{
    glCullFace(GL_BACK);
    psc::gl::checkError("cull back");
    Position viewPos = m_naviGlArea->get_viewpos();
    float xEarthOffs{EARTH_OFFS};
    float xMoonOffs{0.0f};
    if (viewPos.z <= EARTH_DIST_CENTER) {
        xEarthOffs = 0.0f;   // on zoom move to center
        xMoonOffs = 160.0f + (EARTH_DIST_CENTER - viewPos.z) * 8.0f;
    }
    else if (viewPos.z < (EARTH_DIST_CENTER - EARTH_OFFS)) {
        xEarthOffs = (std::abs(EARTH_DIST_CENTER) - viewPos.z);
        xMoonOffs = ((EARTH_DIST_CENTER - EARTH_OFFS) - viewPos.z) * 8.0f;
    }
    Matrix earthProj = glm::translate(projin, glm::vec3{xEarthOffs, 0.0f, 0.0f});
    Matrix earthProjView = earthProj * view;
    auto learth = m_earth.lease();
    auto ldayTex = m_dayTex.lease();
    auto lnightTex = m_nightTex.lease();
    auto lnormalMapTex = m_normalMapTex.lease();
    auto lspeculatMapTex = m_speculatMapTex.lease();
    auto lweatherTex = m_weatherLayer->getWeatherTex().lease();
    if (learth
     && ldayTex
     && lnightTex
     && lnormalMapTex
     && lspeculatMapTex) {
        // use a modified transform to display earth with a offset, issue: distorted shape ...
        // earth
        m_earthContext->use();
        psc::gl::checkError("useSpherectx");
        ldayTex->use(GL_TEXTURE0);
        lnightTex->use(GL_TEXTURE1);
        lnormalMapTex->use(GL_TEXTURE2);
        lspeculatMapTex->use(GL_TEXTURE3);

        if (lweatherTex) {
            lweatherTex->use(GL_TEXTURE4);
        }
        psc::gl::checkError("tex use");

        Position lightPos = m_light * m_config->getDistance();
        m_earthContext->setLight(lightPos, m_config->getAmbient(), m_config->getDiffuse(),
                            m_config->getSpecular(), m_config->getTwilight(),
                            m_config->getSpecularPower(),
                            m_config->getWeatherTransparency());
        m_earthContext->setDebug(m_config->getDebug());
        // used for normal map
        glm::mat4 modelViewMatrix = view * learth->getTransform();
        glm::mat3 modelView3x3Matrix = glm::mat3(modelViewMatrix); // Take the upper-left part of ModelViewMatrix
        m_earthContext->setModelView(modelView3x3Matrix);
        m_earthContext->setModel(learth->getTransform());
        m_earthContext->setView(view);

        //learth->display(m_earthContext, earthProjView);
        m_earthContext->display(earthProjView);

        m_earthContext->unuse();
        ldayTex->unuse();
        lnightTex->unuse();
        lnormalMapTex->unuse();
        lspeculatMapTex->unuse();
        lweatherTex->unuse();
        //Rotational rinv(rot.getPhi(), rot.getTheta(), rot.getPsi());
        //m_timezoneInfo->updateRot(rinv);
        Matrix projViewSphere = earthProjView * learth->getTransform();
        m_markContext->use();
        glLineWidth(1.0f);      // 2.0f has deprecated issues win/intel ogl
        // pointSize set in shader and enabled by glEnable(GL_PROGRAM_POINT_SIZE);
        m_markContext->display(projViewSphere);
        m_markContext->unuse();

        m_earthTextContext->use();
        Color cGreen = Color(0.0f, 1.f, 0.5f);
        m_earthTextContext->setColor(cGreen);
        m_earthTextContext->display(projViewSphere);
        m_earthTextContext->unuse();
    }
    else {
        m_log->log(psc::log::Level::Error, [&] {
            return psc::fmt::format("missing resource to display earth earth {} dayTex {} nightTex {} normTex {} spec {} weather {}"
                    , learth.operator bool(), ldayTex.operator bool(), lnightTex.operator bool(), lnormalMapTex.operator bool(), lspeculatMapTex.operator bool(), lweatherTex.operator bool());
        });
    }
    m_textContext->use();
    float width = m_naviGlArea->get_width();
    float height = m_naviGlArea->get_height();
    auto ltext = m_text.lease();
    if (ltext) {
        Color cBlue = Color(0.3f, 0.5f, 1.0f);
        m_textContext->setColor(cBlue);
        Glib::DateTime date = Glib::DateTime::create_now_local();
        std::string prepared = customize_time(m_config->getTimeFormat());
        Glib::ustring buffer = date.format(prepared);
        Matrix projFix = glm::orthoLH(-7.0f, std::max(width/33.0f, 15.0f), -1.0f, height / 20.0f, getZNear(), getZFar());
        ltext->setText(buffer);        // display as HUD with simple transform
        //ltext->display(m_textContext,  projFix);
        m_textContext->display(projFix);
    }
    m_textContext->unuse();
    auto lmoon = m_moon.lease();
    auto lmoonTex = m_moonTex.lease();
    if (lmoon
     && lmoonTex) {
        Position p_moon(MOON_XOFFS + xMoonOffs, 0.0f, 0.0f);    // avoid clipping by moving moon
        lmoon->setPosition(p_moon);
        // the moon is relative to its size far away, so a perspective will limit our view at the sides (matters for phase))
        //    use ortho which represents this situation best
        float winSizeMin = std::min(width, height);
        float winSizeDiv = winSizeMin / 10.0f;
        // use LH as this makes out z-clip values get positive
        Matrix moonProj = glm::ortho(-width / 10.0f, width / 10.0f, -winSizeDiv, winSizeDiv, -50.0f, 50.0f); // -100.0f, 20.0f
        Matrix moonView{1.0f};

        Matrix moonProjView = moonProj * moonView;
        // to reach the expected result clip moon not earth needed to modified (as earth is fixed, i know, Galileo will not agree)
        // moon
        m_moonContext->use();
        lmoonTex->use(GL_TEXTURE0);
        m_moonContext->setLight(m_moonLight);

        m_moonContext->display(moonProjView);
        //lmoon->display(m_moonContext, moonProjView);

        m_moonContext->unuse();
        lmoonTex->unuse();
    }
    else {
        m_log->log(psc::log::Level::Error, [&] {
            return psc::fmt::format("missing resource to display moon {} tex {}"
                    , lmoon.operator bool(), lmoonTex.operator bool());
        });
    }
}

Glib::ustring
GlSphereView::hm(const double& timeM)
{
	int h = (int)timeM / 60;
	int m = (int)timeM % 60;
	Glib::ustring hm(psc::fmt::format("{:02d}:{:02d}", h, m));
	return hm;
}

// prepare time-format with our extension %rise,%set,%D,%weather and \n
Glib::ustring
GlSphereView::customize_time(Glib::ustring prepared)
{
    auto pos = prepared.find("%D", 0);
    if (pos != Glib::ustring::npos) { // use std format with %D for declication
        Glib::ustring d(psc::fmt::format("{:.1f}°", m_earth_declination_deg));
        prepared.replace(pos, 2, d);
    }
	pos = prepared.find("%rise", 0);
    if (pos != Glib::ustring::npos) {
        auto shm = hm(m_sunRise);
        prepared.replace(pos, 5, shm);
    }
	pos = prepared.find("%set", 0);
    if (pos != Glib::ustring::npos) {
        auto shm = hm(m_sunSet);
        prepared.replace(pos, 4, shm);
    }
    pos = prepared.find("%weather", 0);
    if (pos != Glib::ustring::npos) {
        Glib::ustring info;
        if (m_weatherLayer) {
            info = m_weatherLayer->getLatest();
        }
        prepared.replace(pos, 8, info);
    }
    prepared = StringUtils::replaceAll(prepared, "\\n", "\n");
    return prepared;
}

psc::gl::aptrGeom2
GlSphereView::on_click_select(GdkEventButton* event, float mx, float my)
{
    auto selected = m_markContext->hit2(mx, my);
    if (selected) {
        m_geoEventLayer->showInfo(selected);
    }
    return psc::gl::aptrGeom2();    // as we don't want to "move" objects
}

bool
GlSphereView::on_motion_notify_event(GdkEventMotion* event, float mx, float my)
{
    bool btn = (event->state & (Gdk::ModifierType::BUTTON1_MASK
                              | Gdk::ModifierType::BUTTON2_MASK
                              | Gdk::ModifierType::BUTTON3_MASK)) != 0;
    if (!btn)  {
        if (m_timezoneLayer) {
            m_timezoneLayer->setAllVisible(false);
        }
        if (m_geoEventLayer) {
            m_geoEventLayer->setAllVisible(false);
        }
        auto globe = m_earthContext->hit2(mx, my);
        if (!globe) {
            m_timezoneLayer->setDotVisible(false);
            return false;
        }
        m_timezoneLayer->setDotVisible(true);
        auto selected = m_markContext->hit2(mx, my);
        if (selected) {
            if (auto lsel = selected.lease()) {
                lsel->setVisible(true);
            }
        }
        m_naviGlArea->queue_draw();
    }
    return false;
}

Rotational
GlSphereView::get_rotation()
{
    return Rotational(m_config->getLatitude(), -180.0f+m_config->getLongitude(), 0.0f);   // Greenwich is at 180° as texture is cut this way (date border)
}

void
GlSphereView::pos_update()
{
    Rotational rot = get_rotation();
    m_naviGlArea->setRotation(rot);
    m_naviGlArea->updateView();
    m_naviGlArea->queue_draw();
}

void
GlSphereView::lon_changed(Gtk::SpinButton* lon_spin)
{
    m_config->setLongitude(lon_spin->get_value_as_int());
    pos_update();
}

void
GlSphereView::lat_changed(Gtk::SpinButton* lat_spin)
{
    m_config->setLatitude(lat_spin->get_value_as_int());
    pos_update();
}

void
GlSphereView::setDayTextureFile(std::string &dayTex)
{
    bool def = true;
    if (dayTex.length() > 0) {
        try {
            m_dayTex = psc::gl::Tex2::fromFile(dayTex);
            def = false;
            m_config->setDayTextureFile(dayTex);
        }
        catch (const Glib::Error &exc) {
            showMessage(
                    psc::fmt::vformat(
                        _("Error {} setting {} texture")
                        , psc::fmt::make_format_args(exc, "day"))
                    , Gtk::MessageType::MESSAGE_ERROR);
        }
    }
    if (def) {
        m_dayTex = psc::gl::Tex2::fromFile(findFile("2k_earth_daymap.jpg"));
        m_config->setDayTextureFile("");
    }
    m_naviGlArea->queue_draw();
}

void
GlSphereView::ambient_changed(Gtk::Scale* ambient)
{
    m_config->setAmbient(ambient->get_value());
    m_naviGlArea->queue_draw();
}

void
GlSphereView::diffuse_changed(Gtk::Scale* diffuse)
{
    m_config->setDiffuse(diffuse->get_value());
    m_naviGlArea->queue_draw();
}

void
GlSphereView::specular_changed(Gtk::Scale* specular)
{
    m_config->setSpecular(specular->get_value());
    m_naviGlArea->queue_draw();
}

void
GlSphereView::twilight_changed(Gtk::Scale* twilight)
{
    m_config->setTwilight(twilight->get_value() / 180.0f); // degree to dot -1..1
    m_naviGlArea->queue_draw();
}

void
GlSphereView::debug_changed(Gtk::CheckButton* debug)
{
    m_config->setDebug(debug->get_active() ? 1 : 0);
    m_naviGlArea->queue_draw();
}

void
GlSphereView::specular_power_changed(Gtk::Scale* specular_pow)
{
    m_config->setSpecularPower(specular_pow->get_value());
    m_naviGlArea->queue_draw();
}

void
GlSphereView::distance_changed(Gtk::Scale* distance)
{
    m_config->setDistance(distance->get_value());
    m_naviGlArea->queue_draw();
}

void
GlSphereView::setNightTextureFile(std::string &nightTex)
{
    bool def = true;
    if (nightTex.length() > 0) {
        try {
            m_nightTex = psc::gl::Tex2::fromFile(nightTex);
            def = false;
            m_config->setNightTexureFile(nightTex);
        }
        catch (const Glib::Error &exc) {
            showMessage(
                    psc::fmt::vformat(
                        _("Error {} setting {} texture")
                        , psc::fmt::make_format_args(exc, "night"))
                    , Gtk::MessageType::MESSAGE_ERROR);
        }
    }
    if (def) {
        m_nightTex = psc::gl::Tex2::fromFile(findFile("2k_earth_nightmap.jpg"));
		//m_nightTex = Tex::fromResource(RESOURCE::resource("2k_earth_nightmap.jpg"));
        m_config->setNightTexureFile("");
    }
    m_naviGlArea->queue_draw();
}

std::shared_ptr<Weather>
GlSphereView::get_weather()
{
    std::shared_ptr<Weather> weather;
    if (m_weatherLayer) {
        weather = m_weatherLayer->get_weather();
    }
    return weather;
}

void
GlSphereView::request_weather_product()
{
    if (m_weatherLayer) {
        m_weatherLayer->request_weather_product();
    }
}

std::shared_ptr<Weather>
GlSphereView::refresh_weather_service()
{
    std::shared_ptr<Weather> weather;
    if (m_weatherLayer) {
        weather = m_weatherLayer->refresh_weather_service();
    }
    return weather;
}

void
GlSphereView::showMessage(const std::string& msg, Gtk::MessageType msgType)
{
    Gtk::MessageDialog dialog(msg, false, msgType, Gtk::BUTTONS_CLOSE);
    dialog.run();
    dialog.hide();
}

void
GlSphereView::time_format_changed(Gtk::Entry *time_format)
{
    m_config->setTimeFormat(time_format->get_text());
    m_naviGlArea->queue_draw();
}

void
GlSphereView::weather_transparency_changed(Gtk::Scale *weather_transparency)
{
    double transparency = weather_transparency->get_value();
    m_config->setWeatherTransparency(transparency);
    //apply_weather_alpha(m_weather_pix); // now apply alpha for all pixels...
    //update_weather_tex(); // not needed as we do not recalculate alpha values
    m_naviGlArea->queue_draw();
}


double
GlSphereView::julianDate()
{
    // https://www.subsystems.us/uploads/9/8/9/4/98948044/moonphase.pdf
    Glib::DateTime date = Glib::DateTime::create_now_utc();
    //Glib::DateTime date = Glib::DateTime::create_utc(2017, 3, 1, 0, 0, 0);
    int Y = date.get_year();
    int M = date.get_month();
    int D = date.get_day_of_month();
    if (M < 3) {
        Y = Y - 1;
        M = M + 12;
    }
    int A = Y / 100;
    int B = A / 4;
    int C = 2 - A + B;
    double E = std::floor(365.25 * (double)(Y+4716));
    double F = std::floor(30.6001 * (double)(M+1));
    double JD = C + D + E + F - 1524.5;
    //double t = (double)(date.get_hour() * 60 + date.get_minute()) / (24.0 * 60.0);
    //JD += t;
    return JD;
}


void
GlSphereView::calcuateMoonLight()
{
    Glib::DateTime  now = Glib::DateTime::create_now_utc();
    auto jd = Moon::asJulianDate(now);
    auto r = static_cast<float>(Moon::moonPhase(jd));
    float x = -std::sin(r);
    float y = 0.0f;
    float z = -std::cos(r);
    m_moonLight = Vector(x, y, z);
}

std::string
GlSphereView::findFile(const std::string& name)
{
    auto globalDir = Gio::File::create_for_path(PACKAGE_DATA_DIR);
    auto resFile = globalDir->get_child(name);
    if (resFile->query_exists()) {
        return resFile->get_path();
    }
    // locate file when run from build
    auto resDir = psc::util::Files::getSrcRelativeDir(m_exec, "res");
    auto resFDir = Gio::File::create_for_path(resDir);
    resFile = resFDir->get_child(name);
    if (!resFile->query_exists()) {
        std::cout << "GlSphereView::findFile file"
                  << name << " not found"
                  << " globalDir " << globalDir->get_path()
                  << " resDir " << resDir << std::endl;
    }
    return resFile->get_path();
}

void
GlSphereView::closeConfigDlg()
{
    m_glGlobeWindow->closeConfigDlg();
}

void GlSphereView::save_config()
{
    m_glGlobeWindow->save_config();
}

void
GlSphereView::on_action_preferences()
{
    m_glGlobeWindow->on_action_preferences();
}

std::string
RESOURCE::resource(const char *file)
{
    return std::string(RESOURCE::PREFIX) + std::string(file);
}

