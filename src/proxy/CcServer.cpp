/* XMRig
 * Copyright 2014-2021 fireice-uk
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program. If not, see <http://www.gnu.org/licenses/>.
 */

#include "proxy/CcServer.h"
#include "3rdparty/rapidjson/document.h"
#include "base/io/json/Json.h"

#include <algorithm>


const char *xmrig::CcServer::kField    = "cc-server";
const char *xmrig::CcServer::kUrl      = "url";
const char *xmrig::CcServer::kClientId = "client-id";
const char *xmrig::CcServer::kToken    = "token";
const char *xmrig::CcServer::kInterval = "interval";


void xmrig::CcServer::load(const rapidjson::Value &value)
{
    if (!value.IsObject()) {
        return;
    }

    m_url      = Json::getString(value, kUrl);
    m_clientId = Json::getString(value, kClientId);
    m_token    = Json::getString(value, kToken);
    m_interval = std::max(Json::getUint(value, kInterval, m_interval), 5U);
}


rapidjson::Value xmrig::CcServer::toJSON(rapidjson::Document &doc) const
{
    using namespace rapidjson;

    auto &allocator = doc.GetAllocator();

    Value obj(kObjectType);

    obj.AddMember(StringRef(kUrl),      m_url.toJSON(), allocator);
    obj.AddMember(StringRef(kClientId), m_clientId.toJSON(), allocator);
    obj.AddMember(StringRef(kToken),    m_token.toJSON(), allocator);
    obj.AddMember(StringRef(kInterval), m_interval, allocator);

    return obj;
}
