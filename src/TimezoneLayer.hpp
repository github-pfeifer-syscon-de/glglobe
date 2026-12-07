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

#include <memory>

class TimezoneInfo;
class MarkContext;
class TextContext;
class Config;
namespace psc::gl {
    class Font2;
}

#include "TimezoneInfo.hpp"

class TimezoneLayer {
public:
    explicit TimezoneLayer(const std::shared_ptr<Config>& config);
    explicit TimezoneLayer(const TimezoneLayer& other) = delete;
    virtual ~TimezoneLayer() = default;

    void updateTime();
    void createGeometry(MarkContext *markContext, TextContext *earthTextContext, const std::shared_ptr<psc::gl::Font2>& font);
    void setAllVisible(bool visible);
    void setDotVisible(bool visible);
private:
    std::shared_ptr<Config> m_config;

    std::vector<Tz> zones;

};
