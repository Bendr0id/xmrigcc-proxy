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

#include "cc/CCClient.h"

#ifdef XMRIG_FEATURE_HTTP

#include "3rdparty/rapidjson/document.h"
#include "3rdparty/rapidjson/stringbuffer.h"
#include "3rdparty/rapidjson/writer.h"
#include "base/io/json/Json.h"
#include "base/io/log/Log.h"
#include "base/io/log/backends/RemoteLog.h"
#include "base/net/http/Fetch.h"
#include "base/net/http/HttpData.h"
#include "base/kernel/Platform.h"
#include "base/kernel/Process.h"
#include "base/net/http/HttpListener.h"
#include "base/tools/Timer.h"
#include "base/tools/String.h"

#include <fmt/format.h>
#include "core/Controller.h"
#include "core/config/Config.h"
#include "proxy/CcServer.h"
#include "proxy/Counters.h"
#include "proxy/Miner.h"
#include "proxy/StatsData.h"
#include "proxy/workers/Worker.h"
#include "proxy/workers/Workers.h"
#include "version.h"

#include <algorithm>
#include <cstdlib>
#include <ctime>
#include <cinttypes>


namespace xmrig {


static inline double normalize(double value)
{
    return std::round(value * 100) / 100;
}


CCClient::CCClient(Controller *controller) :
    m_controller(controller),
    m_token(controller->config()->ccServer().token()),
    m_interval(controller->config()->ccServer().interval())
{
    m_httpListener = std::make_shared<HttpListener>(this, "cc-push");

    std::string url = controller->config()->ccServer().url().data();

    if (url.compare(0, 8, "https://") == 0) {
        m_tls = true;
        url = url.substr(8);
    }
    else if (url.compare(0, 7, "http://") == 0) {
        url = url.substr(7);
    }

    if (!url.empty() && url.find('/') != std::string::npos) {
        url = url.substr(0, url.find('/'));
    }

    // URL parsing must never throw: a malformed "cc-server.url" is a config
    // mistake, and it should disable the push instead of aborting the proxy
    const auto colon = url.rfind(':');
    if (colon != std::string::npos) {
        const std::string portPart = url.substr(colon + 1);

        if (!portPart.empty() &&
            portPart.find_first_not_of("0123456789") == std::string::npos) {
            const long portValue = std::strtol(portPart.c_str(), nullptr, 10);

            if (portValue > 0 && portValue < 65535) {
                m_port = static_cast<uint16_t>(portValue);
            }
        }

        m_host = String(url.substr(0, colon).c_str());
    }
    else {
        m_host = String(url.c_str());
        m_port = m_tls ? 443 : 80;
    }

    m_valid = !m_host.isEmpty() && m_port > 0 && m_port < 65535;

    m_path  = "/client/setClientStatus?clientId=";
    m_path += controller->config()->ccServer().clientId().data();
}


CCClient::~CCClient()
{
    delete m_timer;
}


void CCClient::start()
{
    if (!m_valid) {
        LOG_ERR("cc-server: invalid url '%s', status push disabled", m_controller->config()->ccServer().url().data());
        return;
    }

    m_timer = new Timer(this);
    m_timer->start(2000, m_interval * 1000);

    LOG_INFO("cc-server: pushing status to %s:%d as '%s' every %" PRIu32 "s",
             m_host.data(), m_port, m_controller->config()->ccServer().clientId().data(), m_interval);
}


void CCClient::onHttpData(const HttpData &data)
{
    if (data.status != 200) {
        LOG_WARN("cc-server: request failed (status %" PRId64 ")", static_cast<int64_t>(data.status));
        return;
    }

    if (data.body.empty()) {
        return;
    }

    // a GET carries the config we asked for, a POST reply may carry a command
    if (data.method == HTTP_GET) {
        applyConfig(data.body);
        return;
    }

    handleCommand(data.body);
}


bool CCClient::handleCommand(const std::string &body)
{
    using namespace rapidjson;

    Document doc;
    if (doc.Parse(body.c_str()).HasParseError() || !doc.IsObject()) {
        return false;
    }

    if (!doc.HasMember("control_command") || !doc["control_command"].IsObject()) {
        return false;
    }

    const auto &cmd = doc["control_command"];
    if (!cmd.HasMember("command") || !cmd["command"].IsString()) {
        return false;
    }

    const std::string command = cmd["command"].GetString();

    if (command == "PUBLISH_CONFIG") {
        LOG_INFO("cc-server: publish requested, sending current config");
        pushConfig(command);
        return true;
    }

    if (command == "UPDATE_CONFIG") {
        LOG_INFO("cc-server: update requested, fetching config from server");
        fetchConfig();
        return true;
    }

    LOG_WARN("cc-server: command '%s' is not supported by the proxy", command.c_str());
    return true;
}


void CCClient::applyConfig(const std::string &body)
{
    // the watcher reloads on file change, so writing the received JSON is the
    // whole update: no restart, no supervisor involvement
    const auto fileName = m_controller->config()->fileName();
    if (fileName.isEmpty()) {
        LOG_ERR("cc-server: no config file to update");
        return;
    }

    rapidjson::Document doc;
    if (doc.Parse(body.c_str()).HasParseError() || !doc.IsObject()) {
        LOG_ERR("cc-server: received config is not valid JSON");
        return;
    }

    if (!Json::save(fileName, doc)) {
        LOG_ERR("cc-server: could not write %s", fileName.data());
        return;
    }

    LOG_INFO("cc-server: config written to %s, watcher reloads it", fileName.data());
}


void CCClient::fetchConfig()
{
    // pull the config the dashboard pushed, write it to the watched config file:
    // Base::onFileChanged reloads it automatically (same as a manual edit)
    FetchRequest req(HTTP_GET, m_host, m_port,
                     String((std::string("/client/getConfig?clientId=") +
                             m_controller->config()->ccServer().clientId().data()).c_str()),
                     m_tls, true);
    req.timeout = 10000;

    if (!m_token.isEmpty()) {
        req.headers.emplace("Authorization", std::string("Bearer ") + m_token.data());
    }

    fetch("cc", std::move(req), m_httpListener);
}


void CCClient::pushConfig(const std::string &command)
{
    using namespace rapidjson;

    // the proxy has no config store on the server side; it uploads its running
    // config through the same endpoint the miner uses, so the dashboard can show it
    Document configDoc(kObjectType);
    m_controller->config()->getJSON(configDoc);

    FetchRequest req(HTTP_POST, m_host, m_port,
                     String((std::string("/client/setClientConfig?clientId=") +
                             m_controller->config()->ccServer().clientId().data()).c_str()),
                     configDoc, m_tls, true);
    req.timeout = 10000;

    if (!m_token.isEmpty()) {
        req.headers.emplace("Authorization", std::string("Bearer ") + m_token.data());
    }

    LOG_INFO("cc-server: uploading config (%s)", command.c_str());
    fetch("cc", std::move(req), m_httpListener);
}


void CCClient::onTimer(const Timer *)
{
    push();
}


void CCClient::push()
{
    using namespace rapidjson;

    // push the exact same ClientStatus document a miner pushes: the dashboard
    // then renders proxy and miner rows from one code path
    Document doc(kObjectType);
    auto &allocator = doc.GetAllocator();
    Value body(kObjectType);
    auto &clientStatus = body;
    auto &config    = *m_controller->config();
    auto &stats     = m_controller->statsData();

    clientStatus.AddMember("client_id",   StringRef(config.ccServer().clientId().data()), allocator);
    clientStatus.AddMember("current_status", "RUNNING", allocator);
    clientStatus.AddMember("is_proxy",    true, allocator);
    clientStatus.AddMember("version",     StringRef(APP_VERSION), allocator);

    // the upstream the proxy mines against - that is the miner's "current pool"
    const auto &pools = config.pools().data();
    if (!pools.empty()) {
        const auto &pool = pools.front();
        clientStatus.AddMember("current_pool",      StringRef(pool.url().data()), allocator);
        clientStatus.AddMember("current_pool_user", StringRef(pool.user().data()), allocator);
        clientStatus.AddMember("current_pool_pass", StringRef(pool.password().data()), allocator);
        clientStatus.AddMember("current_algo_name", StringRef(pool.algorithm().isValid() ? pool.algorithm().name() : "auto"), allocator);
    }
    else {
        clientStatus.AddMember("current_pool",      "", allocator);
        clientStatus.AddMember("current_pool_user", "", allocator);
        clientStatus.AddMember("current_pool_pass", "", allocator);
        clientStatus.AddMember("current_algo_name", "invalid", allocator);
    }

    // what miners dial: the only host/port that means something on a proxy
    const auto &binds = config.bind();
    String bindAddress;
    if (!binds.empty()) {
        bindAddress = String(fmt::format("{}:{}", binds.front().host(), binds.front().port()).c_str());
    }
    clientStatus.AddMember("bind_address", bindAddress.toJSON(), allocator);

    // the proxy's StatsData carries kH/s (see TickingCounter and the proxy print
    // line), while the dashboard and the miner speak H/s - scale here, in one
    // place, instead of changing the proxy's own accounting
    constexpr double kHashrateScale = 1000.0;

    clientStatus.AddMember("hashrate_short",   normalize(stats.hashrate[0] * kHashrateScale), allocator);
    clientStatus.AddMember("hashrate_medium",  normalize(stats.hashrate[1] * kHashrateScale), allocator);
    clientStatus.AddMember("hashrate_long",    normalize(stats.hashrate[2] * kHashrateScale), allocator);
    clientStatus.AddMember("hashrate_highest", normalize(stats.hashrate[3] * kHashrateScale), allocator);

    // proxy counters
    clientStatus.AddMember("miners_connected",     stats.miners, allocator);
    clientStatus.AddMember("miners_connected_max", stats.maxMiners, allocator);
    clientStatus.AddMember("workers_count",        static_cast<uint64_t>(m_controller->workers().size()), allocator);
    clientStatus.AddMember("upstreams_active",     stats.upstreams.active, allocator);
    clientStatus.AddMember("upstreams_error",      stats.upstreams.error, allocator);

    // share statistics, identical field names to the miner
    clientStatus.AddMember("shares_good",   stats.accepted, allocator);
    clientStatus.AddMember("shares_total",  stats.accepted + stats.rejected + stats.invalid + stats.expired, allocator);
    clientStatus.AddMember("hashes_total",  stats.hashes, allocator);
    clientStatus.AddMember("avg_time",      stats.avgTime(), allocator);
    // the miner reports uptime in milliseconds and the dashboard divides by 1000;
    // the proxy's StatsData keeps seconds (it divides by them internally), so
    // convert here instead of touching the proxy's own accounting
    clientStatus.AddMember("uptime",        static_cast<uint64_t>(stats.uptime()) * 1000, allocator);
    clientStatus.AddMember("last_status_update", static_cast<uint64_t>(std::time(nullptr)), allocator);

    // remote log, drained exactly like the miner does
    const std::string logRows = RemoteLog::getRows();
    clientStatus.AddMember("log", Value(logRows.c_str(), static_cast<SizeType>(logRows.size()), allocator), allocator);

    // the miner wraps everything in "client_status"; the server parses that envelope
    doc.AddMember("client_status", body, allocator);

    FetchRequest req(HTTP_POST, m_host, m_port, String(m_path.c_str()), doc, m_tls, true);
    req.timeout = 10000;

    // /client/* is bearer protected, exactly like the miner's push
    if (!m_token.isEmpty()) {
        req.headers.emplace("Authorization", std::string("Bearer ") + m_token.data());
    }

    fetch("cc", std::move(req), m_httpListener);
}

} // namespace xmrig


#endif /* XMRIG_FEATURE_HTTP */
