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

#ifndef XMRIG_CCREPORTER_H
#define XMRIG_CCREPORTER_H


#include "base/kernel/interfaces/IHttpListener.h"
#include "base/tools/Object.h"
#include "base/tools/String.h"
#include "base/net/http/HttpData.h"
#include "base/kernel/interfaces/ITimerListener.h"


namespace xmrig {


class Controller;
class HttpListener;
class Timer;


/*!
 * \class CCClient
 * \brief Pushes the proxy status (summary/workers/miners/log) to the XMRigCC C&C
 *        server, following the same client-pushed model as the miners
 *        (POST /client/setProxyStatus?clientId=...). Outbound only, works
 *        behind NAT/firewalls. The push response may carry a queued control
 *        command, which is executed here - restart and a full exit are
 *        supported, the rest is answered with a log line so the dashboard
 *        shows why it did not happen.
 */
class CCClient : public IHttpListener, public ITimerListener
{
public:
    XMRIG_DISABLE_COPY_MOVE(CCClient)

    CCClient(Controller *controller);
    ~CCClient() override;

    void start();

protected:
    void onHttpData(const HttpData &data) override;
    void onTimer(const Timer *timer) override;

private:
    void push();
    bool handleCommand(const std::string &body);
    void pushConfig(const std::string &command);
    void fetchConfig();
    void applyConfig(const std::string &body);

    Controller *m_controller;
    std::shared_ptr<IHttpListener> m_httpListener;
    String m_host;
    String m_token;
    Timer *m_timer = nullptr;
    std::string m_path;
    bool m_tls = false;
    bool m_valid = false;
    uint16_t m_port = 0;
    uint32_t m_interval = 30U;
};


} // namespace xmrig


#endif /* XMRIG_CCREPORTER_H */