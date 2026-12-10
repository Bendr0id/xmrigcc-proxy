/* XMRig
 * Copyright 2014-2021 fireice-uk
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program. If not, see <http://www.gnu.org/licenses/>.
 */

#ifndef XMRIG_CCSERVER_H
#define XMRIG_CCSERVER_H


#include "3rdparty/rapidjson/fwd.h"
#include "base/tools/String.h"


namespace xmrig {


/*!
 * \class CcServer
 * \brief XMRigCC C&C server registration. The proxy pushes its status to the
 *        server like a miner does (outbound HTTP), so it works behind NAT.
 */
class CcServer
{
public:
    static const char *kField;
    static const char *kUrl;
    static const char *kClientId;
    static const char *kToken;
    static const char *kInterval;

    CcServer() = default;

    void load(const rapidjson::Value &value);
    rapidjson::Value toJSON(rapidjson::Document &doc) const;

    inline bool isEnabled() const                   { return !m_url.isEmpty() && !m_clientId.isEmpty(); }
    inline const String &clientId() const           { return m_clientId; }
    inline const String &token() const              { return m_token; }
    inline const String &url() const                { return m_url; }
    inline uint32_t interval() const                { return m_interval; }

private:
    String m_clientId;
    String m_token;
    String m_url;
    uint32_t m_interval = 30U;
};


} // namespace xmrig


#endif /* XMRIG_CCSERVER_H */
