# 3.5.0
* Synched changes to XMRigCC 3.5.0 (xmrig-6.26.0)
  * RandomX V2 (`rx/2`)
* Removed Virel RandomX variant (`rx/vrl`) [DEAD]
* Removed Tuske RandomX variant (`rx/tuske`) [DEAD]
* Added proxy monitoring: a "cc-server" section makes the proxy push the same ClientStatus document a miner pushes (client/setClientStatus, bearer token), so proxies and miners share one model, one endpoint and one dashboard
* Proxy status reports id, version, bind address, upstream pool, miners (now/max), workers, upstreams (active/error) and hashrate; the dashboard graphs miners connected and hashrate per proxy
* Proxy config exchange: the dashboard can pull the running config, edit it and push it back - the proxy applies it through its own config file watcher, no restart needed
* Fixed hashrate unit: the proxy reports kH/s while the dashboard expects H/s, so pushed hashrate is now scaled
* Hardened "cc-server.url" parsing: a malformed url disables the status push instead of aborting the proxy, and out-of-range ports are rejected instead of silently truncated

# 3.4.8
* Synched changes to XMRigCC 3.4.8
  * Added Virel(VRL) RandomX variant (rx/vrl)
# 3.4.6
* Synched changes to XMRigCC 3.4.6
  * Removed Bonero
# 3.4.5
* Synched changes to XMRigCC 3.4.5
* Fixed daemon solo mining Bonero v18 (Config: algo=rx/0, coin=Bonero)
# 3.4.2
* Synched changes to XMRigCC 3.4.2
* Support for RandomXEQ (Equilibria)
# 3.4.1
* Synched changes to XMRigCC 3.4.1
* Support for RandomTuske
* Removed Lozzax
# 3.4.0
* Synched changes to XMRigCC 3.4.0
* Support for Zephyr
# 3.3.3
* Synched changes to XMRigCC 3.3.3
# 3.3.2
* Synched changes to XMRigCC 3.3.2 / xmrig-proxy 6.19.2-dev (wownero fix)
    * cryptonight (0/1/2/r/fast/half/xao/rto/gpu/rwz/zls/double/conceal)
    * cryptonight-lite (0/1)
    * cryptonight-heavy (0/tube/xhv)
    * cryptonight-pico (0/tlo)
    * cryptonight-extremelite (upx2)
    * randomx (0/wow/arq/sfx/keva/lozzax/xdag)
    * argon2/chukwa
    * argon2/chukwav2
    * argon2/chukwa-lite (ninja)
# 3.3.1
* Synched changes to XMRigCC 3.3.1 / xmrig-proxy 6.18.1-dev
    * cryptonight (0/1/2/r/fast/half/xao/rto/gpu/rwz/zls/double/conceal)
    * cryptonight-lite (0/1)
    * cryptonight-heavy (0/tube/xhv)
    * cryptonight-pico (0/tlo)
    * cryptonight-extremelite (upx2)
    * randomx (0/wow/arq/sfx/keva/lozzax/xdag)
    * argon2/chukwa
    * argon2/chukwav2
    * argon2/chukwa-lite (ninja)
# 2.8.4
* Synched changes to support XMRigCC 2.8.4
    * cryptonight (0/1/2/r/fast/half/xao/rto/gpu/rwz/zls/double/conceal/cache_hash)
    * cryptonight-lite (0/1)
    * cryptonight-heavy (0/tube/xhv)
    * cryptonight-pico (0/tlo)
    * cryptonight-extremelite (upx2)
    * randomx (0/wow/arq/sfx/keva/panthera)
    * argon2/chukwa
    * argon2/chukwav2
    * argon2/chukwa-lite (ninja)
    * astrobwt
# 2.8.2
* Synched changes to support XMRigCC 2.8.2
    * cryptonight (0/1/2/r/fast/half/xao/rto/rwz/zls/double/conceal)
    * cryptonight-lite (0/1)
    * cryptonight-heavy (0/tube/xhv)
    * cryptonight-pico (0/tlo)
    * cryptonight-extremelite (upx2)
    * randomx (0/wow/arq/sfx/keva/panthera)
    * argon2/chukwa
    * argon2/chukwav2
    * argon2/chukwa-lite (ninja)
    * astrobwt
# v2.8.0
* Synched changes to support XMRigCC 2.8.0
    * cryptonight (0/1/2/r/fast/half/xao/rto/rwz/zls/double/conceal)
    * cryptonight-lite (0/1)
    * cryptonight-heavy (0/tube/xhv)
    * cryptonight-pico (0/tlo)
    * cryptonight-extremelite (upx2)
    * randomx (0/wow/loki/arq/sfx/keva/panthera)
    * argon2/chukwa
    * argon2/chukwa-lite (ninja)
    * astrobwt
# v2.7.0
* Synched changes to support XMRigCC 2.7.0
    * cryptonight (0/1/2/r/fast/half/xao/rto/rwz/zls/double/conceal)
    * cryptonight-lite (0/1)
    * cryptonight-heavy (0/tube/xhv)
    * cryptonight-pico (0/tlo)
    * cryptonight-extremelite (upx2)
    * randomx (0/wow/loki/arq/sfx/keva)
    * argon2/chukwa
    * argon2/chukwa-lite (ninja/pengo)
    * astrobwt
