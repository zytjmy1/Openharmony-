/*
 * Copyright (c) 2024 iSoftStone Education Co., Ltd.
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */
#include <stddef.h>
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include <fcntl.h>
#include <sys/stat.h>
#include "cJSON.h"
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <sys/poll.h>

#include "cmsis_os2.h"
#include "los_tick.h"
#include "los_task.h"
#include "los_config.h"
#include "los_interrupt.h"
#include "los_debug.h"
#include "los_compiler.h"
#include "los_mux.h"

#include "wifi_device.h"
#include "wifi_event.h"
#include "config_network.h"
#include "lwip/sockets.h"
#include "lwip/netif.h"
#include "lwip/api.h"
#include "lz_hardware.h"
#include "arpa/inet.h"

int GetLocalWifiGw(int *gw);
int GetLocalWifiNetmask(int *netmask);
int SetLocalWifiGw(const int *gw);

#ifdef __cplusplus
#if __cplusplus
extern "C" {
#endif /* __cpluscplus */
#endif /* __cpluscplus */

#define OS_SLEEP_S(val)         ((val) * 1000)
#define OS_TASK_STACK_SIZE      0x4000
#define OS_PORT                 9997
#define RKNC_HEAD               "rknc"
#define RKBC_HEAD               "rkbc"

#define LOG_TAG                 "config_network"

// 该处为Wifi模式默认的SSID和密码，即Flash如为空，则填写默认
// 如需要修改，请直接调用set_wifi_config_route_ssid()和set_wifi_config_route_passwd()函数
// 如需要修改，可以TaskConfigWifiModeEntry()启用上述2个函数
#define ROUTE_SSID              "沐梵民宿"
#define ROUTE_PASSWORD          "MF123456"
// 该处为AP模式的默认SSID和密码，即Flash如为空，则填写默认
// 如需要修改，请直接调用set_wifi_config_ssid()和set_wifi_config_passwd()函数
#define AP_SSID                 "沐梵民宿"
#define AP_PASSWORD             "MF123456"

#define WIFI_SN         "TX01"
#define WIFI_FACTORY    "ISSOH"
#define WIFI_PRODUCT    "TX_SMART_R"


STATIC RKWifiConfig g_wificonfig = {0};

STATIC UINT32 g_wifiTask;
STATIC UINT32 g_softbusliteTask;
STATIC UINT32 g_apTask;

typedef struct
{
    bool   init;
    bool   ap_on;
    bool   sta_on;
    UINT32 muxlock;
} wifi_mode_lock_t;

wifi_mode_lock_t m_wml =
{
    .init   = false,
    .ap_on  = false,
    .sta_on = false,
};

#define MUX_LOCK_TO_TIME  20000


//设置wifi默认配置
void set_default_wifi_config(void)
{
    VendorSet(VENDOR_ID_SN,                (unsigned char *)WIFI_SN,        sizeof(WIFI_SN));
    VendorSet(VENDOR_ID_PRODUCT,           (unsigned char *)WIFI_PRODUCT,   sizeof(WIFI_PRODUCT));
    VendorSet(VENDOR_ID_FACTORY,           (unsigned char *)WIFI_FACTORY,   sizeof(WIFI_FACTORY));
    VendorSet(VENDOR_ID_WIFI_MODE,         (unsigned char *)"STA",          WIFI_MAX_LEN_MODE);
    // VendorSet(VENDOR_ID_WIFI_MODE,         "AP",          WIFI_MAX_LEN_MODE);
    // VendorSet(VENDOR_ID_WIFI_DHCP_SERVER,  "on",          WIFI_MAX_LEN_DHCP);
    // VendorSet(VENDOR_ID_WIFI_DHCP_CLIENT,  "on",          WIFI_MAX_LEN_DHCP);
    // VendorSet(VENDOR_ID_WIFI_IP,           "192.168.2.1", sizeof("192.168.2.1"));
    VendorSet(VENDOR_ID_WIFI_SSID,         (unsigned char *)AP_SSID,        sizeof(AP_SSID));
    VendorSet(VENDOR_ID_WIFI_PASSWD,       (unsigned char *)AP_PASSWORD,    sizeof(AP_PASSWORD));
    VendorSet(VENDOR_ID_WIFI_ROUTE_SSID,   (unsigned char *)ROUTE_SSID,     sizeof(ROUTE_SSID));
    VendorSet(VENDOR_ID_WIFI_ROUTE_PASSWD, (unsigned char *)ROUTE_PASSWORD, sizeof(ROUTE_PASSWORD));
}

static void check_and_set_default_wifi_config_if_needed(void)
{
    unsigned char temp[WIFI_MAX_SN_LEN] = {0};
    if (LZ_HARDWARE_SUCCESS != VendorGet(VENDOR_ID_SN, temp, WIFI_MAX_SN_LEN))
    {
        VendorSet(VENDOR_ID_SN,                (unsigned char *)WIFI_SN,         sizeof(WIFI_SN));
        VendorSet(VENDOR_ID_PRODUCT,           (unsigned char *)WIFI_PRODUCT,    sizeof(WIFI_PRODUCT));
        VendorSet(VENDOR_ID_FACTORY,           (unsigned char *)WIFI_FACTORY,    sizeof(WIFI_FACTORY));
    }
}

// 设置wifi 配置
void set_wifi_config(wifi_config_t wifi_config)
{
    FlashInit();
    
    VendorSet(VENDOR_ID_SN,                (unsigned char *)WIFI_SN,         sizeof(WIFI_SN));
    VendorSet(VENDOR_ID_PRODUCT,           (unsigned char *)WIFI_PRODUCT,    sizeof(WIFI_PRODUCT));
    VendorSet(VENDOR_ID_FACTORY,           (unsigned char *)WIFI_FACTORY,    sizeof(WIFI_FACTORY));
    
    VendorSet(VENDOR_ID_WIFI_MODE,         wifi_config.mode,           sizeof(wifi_config.mode));
    VendorSet(VENDOR_ID_MAC,               wifi_config.hwaddr,         sizeof(wifi_config.hwaddr));
    VendorSet(VENDOR_ID_NET_IP,            wifi_config.ip,             sizeof(wifi_config.ip));
    VendorSet(VENDOR_ID_NET_GW,            wifi_config.gateway,        sizeof(wifi_config.gateway));
    VendorSet(VENDOR_ID_NET_MASK,          wifi_config.mask,           sizeof(wifi_config.mask));
    VendorSet(VENDOR_ID_WIFI_SSID,         wifi_config.ssid,           sizeof(wifi_config.ssid));
    VendorSet(VENDOR_ID_WIFI_PASSWD,       wifi_config.password,       sizeof(wifi_config.password));
    VendorSet(VENDOR_ID_WIFI_ROUTE_SSID,   wifi_config.route_ssid,     sizeof(wifi_config.route_ssid));
    VendorSet(VENDOR_ID_WIFI_ROUTE_PASSWD, wifi_config.route_password, sizeof(wifi_config.route_password));
}

//获取wifi配置
void get_wifi_config(printf_fn pfn, wifi_config_t *wifi_config)
{
    if (wifi_config == NULL)
    {
        return;
    }
    FlashInit();
    VendorGet(VENDOR_ID_SN,                wifi_config->sn,             sizeof(wifi_config->sn));
    VendorGet(VENDOR_ID_PRODUCT,           wifi_config->product,        sizeof(wifi_config->product));
    VendorGet(VENDOR_ID_FACTORY,           wifi_config->factory,        sizeof(wifi_config->factory));
    VendorGet(VENDOR_ID_WIFI_MODE,         wifi_config->mode,           sizeof(wifi_config->mode));
    VendorGet(VENDOR_ID_MAC,               wifi_config->hwaddr,         sizeof(wifi_config->hwaddr));
    VendorGet(VENDOR_ID_NET_IP,            wifi_config->ip,             sizeof(wifi_config->ip));
    VendorGet(VENDOR_ID_NET_GW,            wifi_config->gateway,        sizeof(wifi_config->gateway));
    VendorGet(VENDOR_ID_NET_MASK,          wifi_config->mask,           sizeof(wifi_config->mask));
    VendorGet(VENDOR_ID_WIFI_SSID,         wifi_config->ssid,           sizeof(wifi_config->ssid));
    VendorGet(VENDOR_ID_WIFI_PASSWD,       wifi_config->password,       sizeof(wifi_config->password));
    VendorGet(VENDOR_ID_WIFI_ROUTE_SSID,   wifi_config->route_ssid,     sizeof(wifi_config->route_ssid));
    VendorGet(VENDOR_ID_WIFI_ROUTE_PASSWD, wifi_config->route_password, sizeof(wifi_config->route_password));
    
    if (pfn == NULL)
    {
        return;
    }
    
    pfn("sn:           %s\n", wifi_config->sn);
    pfn("product:      %s\n", wifi_config->product);
    pfn("factory:      %s\n", wifi_config->factory);
    pfn("mode:         %s\n", wifi_config->mode);
    pfn("APssid:       %s\n", wifi_config->ssid);
    pfn("APpasswd:     %s\n", wifi_config->password);
    pfn("route_ssid:   %s\n", wifi_config->route_ssid);
    pfn("route_passwd: %s\n", wifi_config->route_password);
    LOS_Msleep(10);
    
    pfn("mac:          %02x:%02x:%02x:%02x:%02x:%02x\n",
        wifi_config->hwaddr[0], wifi_config->hwaddr[1], wifi_config->hwaddr[2],
        wifi_config->hwaddr[3], wifi_config->hwaddr[4], wifi_config->hwaddr[5]);
    pfn("ip:           %d.%d.%d.%d\n",
        wifi_config->ip[0], wifi_config->ip[1], wifi_config->ip[2], wifi_config->ip[3]);
    pfn("gateway:      %d.%d.%d.%d\n",
        wifi_config->gateway[0], wifi_config->gateway[1], wifi_config->gateway[2], wifi_config->gateway[3]);
    pfn("mask:         %d.%d.%d.%d\n",
        wifi_config->mask[0], wifi_config->mask[1], wifi_config->mask[2], wifi_config->mask[3]);
        
}

//设置wifi模式
void set_wifi_config_mode(printf_fn pfn, uint8_t *md)
{
    if (pfn == NULL) return;

    if (strcasecmp((char *)md, "AP") == 0)
    {
        VendorSet(VENDOR_ID_WIFI_MODE, (unsigned char *)"AP", WIFI_MAX_LEN_MODE);
        pfn("set wifi mode AP\r\n");
    }
    else if (strcasecmp((char *)md, "STA") == 0)
    {
        VendorSet(VENDOR_ID_WIFI_MODE, (unsigned char *)"STA", WIFI_MAX_LEN_MODE);
        pfn("set wifi mode STA\r\n");
    }
    else
    {
        pfn("set wifi mode fail\r\n");
    }
}

void get_wifi_config_mode(printf_fn pfn)
{
    if (pfn == NULL) return;

    unsigned char mode[WIFI_MAX_LEN_MODE] = {0};
    VendorGet(VENDOR_ID_WIFI_MODE, mode, WIFI_MAX_LEN_MODE);
    pfn("mode: %s\r\n", mode);
}

//设置wifi MAC地址
void set_wifi_config_mac(printf_fn pfn, uint8_t *mac)
{
    uint8_t hwaddr[WIFI_MAX_LEN_MAC]  = {0};
    if (mac == NULL)
    {
        return;
    }
    
    FlashInit();
    memcpy(hwaddr, mac, WIFI_MAX_LEN_MAC);
    VendorSet(VENDOR_ID_MAC, hwaddr, WIFI_MAX_LEN_MAC);
    
    wifi_config_t wifi_config = {0};
    VendorGet(VENDOR_ID_MAC, wifi_config.hwaddr, sizeof(wifi_config.hwaddr));
    if (pfn == NULL)
    {
        return;
    }
    pfn("mac:          %02x:%02x:%02x:%02x:%02x:%02x\n",
        wifi_config.hwaddr[0], wifi_config.hwaddr[1], wifi_config.hwaddr[2],
        wifi_config.hwaddr[3], wifi_config.hwaddr[4], wifi_config.hwaddr[5]);
}

//设置ip地址
void set_wifi_config_ip(printf_fn pfn, uint8_t *ip)
{
    uint8_t ipaddr[WIFI_MAX_LEN_IP]  = {0};
    if (ip == NULL)
    {
        return;
    }
    
    FlashInit();
    memcpy(ipaddr, ip, WIFI_MAX_LEN_IP);
    VendorSet(VENDOR_ID_NET_IP, ipaddr, WIFI_MAX_LEN_IP);
    
    wifi_config_t wifi_config = {0};
    VendorGet(VENDOR_ID_NET_IP, wifi_config.ip, sizeof(wifi_config.ip));
    if (pfn == NULL)
    {
        return;
    }
    pfn("ip:           %d.%d.%d.%d\n",
        wifi_config.ip[0], wifi_config.ip[1], wifi_config.ip[2], wifi_config.ip[3]);
}

//设置网关
void set_wifi_config_gw(printf_fn pfn, uint8_t *gw)
{
    uint8_t gateway[WIFI_MAX_LEN_GATEWAY]  = {0};
    if (gw == NULL)
    {
        return;
    }
    
    FlashInit();
    memcpy(gateway, gw, WIFI_MAX_LEN_GATEWAY);
    VendorSet(VENDOR_ID_NET_GW, gateway, WIFI_MAX_LEN_GATEWAY);
    
    wifi_config_t wifi_config = {0};
    VendorGet(VENDOR_ID_NET_GW, wifi_config.gateway, sizeof(wifi_config.gateway));
    if (pfn == NULL)
    {
        return;
    }
    pfn("gateway:      %d.%d.%d.%d\n",
        wifi_config.gateway[0], wifi_config.gateway[1], wifi_config.gateway[2], wifi_config.gateway[3]);
}

//设置子网掩码
void set_wifi_config_mask(printf_fn pfn, uint8_t *m)
{
    uint8_t mask[WIFI_MAX_LEN_MASK]  = {0};
    if (m == NULL)
    {
        return;
    }
    
    FlashInit();
    memcpy(mask, m, WIFI_MAX_LEN_MASK);
    VendorSet(VENDOR_ID_NET_MASK, mask, WIFI_MAX_LEN_MASK);
    
    wifi_config_t wifi_config = {0};
    VendorGet(VENDOR_ID_NET_MASK, wifi_config.mask, sizeof(wifi_config.mask));
    if (pfn == NULL)
    {
        return;
    }
    pfn("mask:         %d.%d.%d.%d\n",
        wifi_config.mask[0], wifi_config.mask[1], wifi_config.mask[2], wifi_config.mask[3]);
}

//设置ap ssid
void set_wifi_config_ssid(printf_fn pfn, uint8_t *s)
{
    if (pfn == NULL) return;

    int len = strlen((char *)s);
    if (len > WIFI_MAX_SSID_LEN)
    {
        pfn("ssid too long\r\n");
        return;
    }
    VendorSet(VENDOR_ID_WIFI_SSID, s, len);
    pfn("set wifi ssid %s\r\n", s);
}

void get_wifi_config_ssid(printf_fn pfn)
{
    if (pfn == NULL) return;

    unsigned char ssid[WIFI_MAX_SSID_LEN] = {0};
    VendorGet(VENDOR_ID_WIFI_SSID, ssid, WIFI_MAX_SSID_LEN);
    pfn("ssid: %s\r\n", ssid);
}

//设置ap passwd
void set_wifi_config_passwd(printf_fn pfn, uint8_t *p)
{
    if (pfn == NULL) return;

    int len = strlen((char *)p);
    if (len > WIFI_MAX_KEY_LEN)
    {
        pfn("passwd too long\r\n");
        return;
    }
    VendorSet(VENDOR_ID_WIFI_PASSWD, p, len);
    pfn("set wifi passwd %s\r\n", p);
}

void get_wifi_config_passwd(printf_fn pfn)
{
    if (pfn == NULL) return;

    unsigned char passwd[WIFI_MAX_KEY_LEN] = {0};
    VendorGet(VENDOR_ID_WIFI_PASSWD, passwd, WIFI_MAX_KEY_LEN);
    pfn("passwd: %s\r\n", passwd);
}

//设置路由wifi  ssid
void set_wifi_config_route_ssid(printf_fn pfn, uint8_t *s)
{
    if (pfn == NULL) return;

    int len = strlen((char *)s);
    if (len > WIFI_MAX_SSID_LEN)
    {
        pfn("ssid too long\r\n");
        return;
    }
    VendorSet(VENDOR_ID_WIFI_ROUTE_SSID, s, len);
    pfn("set wifi route ssid %s\r\n", s);
}

void get_wifi_config_route_ssid(printf_fn pfn)
{
    if (pfn == NULL) return;

    unsigned char route_ssid[WIFI_MAX_SSID_LEN] = {0};
    VendorGet(VENDOR_ID_WIFI_ROUTE_SSID, route_ssid, WIFI_MAX_SSID_LEN);
    pfn("route_ssid: %s\r\n", route_ssid);
}

//设置路由wifi passwd
void set_wifi_config_route_passwd(printf_fn pfn, uint8_t *p)
{
    if (pfn == NULL) return;

    int len = strlen((char *)p);
    if (len > WIFI_MAX_KEY_LEN)
    {
        pfn("passwd too long\r\n");
        return;
    }
    VendorSet(VENDOR_ID_WIFI_ROUTE_PASSWD, p, len);
    pfn("set wifi route passwd %s\r\n", p);
}

void get_wifi_config_route_passwd(printf_fn pfn)
{
    if (pfn == NULL) return;

    unsigned char route_passwd[WIFI_MAX_KEY_LEN] = {0};
    VendorGet(VENDOR_ID_WIFI_ROUTE_PASSWD, route_passwd, WIFI_MAX_KEY_LEN);
    pfn("route_passwd: %s\r\n", route_passwd);
}


////////////////////////////////////////////////////////////////

void TaskConfigNetwork(VOID)
{
    wifi_config_t wifi = {0};
    VendorGet(VENDOR_ID_WIFI_MODE, wifi.mode, WIFI_MAX_LEN_MODE);
    if (strcasecmp((char *)wifi.mode, "ap") == 0)
    {
        SetApModeOn();
    }
    else
    {
        SetWifiModeOn();
    }
}

WifiErrorCode SetApModeOn()
{
    if (!m_wml.init)
    {
        m_wml.init = true;
        LOS_MuxCreate(&m_wml.muxlock);
    }
    LOS_MuxPend(m_wml.muxlock, MUX_LOCK_TO_TIME);
    
    WifiErrorCode error;
    HotspotConfig config = {0};
    LZ_HARDWARE_LOGD(LOG_TAG, "rknetwork SetApModeOn start ...\n");
    
    unsigned char temp[WIFI_MAX_SN_LEN] = {0};
    FlashInit();
    if (LZ_HARDWARE_SUCCESS == VendorGet(VENDOR_ID_SN, temp, WIFI_MAX_SN_LEN))
    {
        wifi_config_t wifi_config = {0};
        if (strcmp(temp, WIFI_SN) != 0)
        {
            LZ_HARDWARE_LOGD(LOG_TAG, "rknetwork get sn from vendor id, sn is error\n");
            LZ_HARDWARE_LOGD(LOG_TAG, "rknetwork wifi config set default\n");
            set_default_wifi_config();
            get_wifi_config(printf, &wifi_config);
        }
        memset(temp, 0, WIFI_MAX_SN_LEN);
        VendorGet(VENDOR_ID_WIFI_SSID,   temp, WIFI_MAX_SN_LEN);
        memcpy(config.ssid, temp, sizeof(config.ssid));
        memset(temp, 0, WIFI_MAX_SN_LEN);
        VendorGet(VENDOR_ID_WIFI_PASSWD, temp, WIFI_MAX_SN_LEN);
        memcpy(config.preSharedKey, temp, sizeof(config.preSharedKey));
    }
    else
    {
        memcpy_s(config.ssid, WIFI_MAX_SSID_LEN, AP_SSID, sizeof(AP_SSID));
        memcpy_s(config.preSharedKey, WIFI_MAX_KEY_LEN, AP_PASSWORD, sizeof(AP_PASSWORD));
    }
    
    config.channelNum = 7;  //1~13
    error = SetHotspotConfig(&config);
    if (error != WIFI_SUCCESS)
    {
        LZ_HARDWARE_LOGE(LOG_TAG, "rknetwork SetHotspotConfig ...error: %d\n", error);
        goto end;
    }
    
    LZ_HARDWARE_LOGD(LOG_TAG, "rknetwork EnableHotspot ...\n");
    
    error = EnableHotspot();
    if (error != WIFI_SUCCESS)
    {
        LZ_HARDWARE_LOGE(LOG_TAG, "rknetwork EnableHotspot ...error: %d\n", error);
        goto end;
    }
    
    LZ_HARDWARE_LOGD(LOG_TAG, "rknetwork EnableHotspot done");
    FlashSetResidentFlag(1);
    m_wml.ap_on = true;
end:
    LOS_MuxPost(m_wml.muxlock);
    return error;
}

WifiErrorCode SetApModeOff()
{
    if (!m_wml.init)
    {
        m_wml.init = true;
        LOS_MuxCreate(&m_wml.muxlock);
    }
    LOS_MuxPend(m_wml.muxlock, MUX_LOCK_TO_TIME);
    
    WifiErrorCode error;
    LZ_HARDWARE_LOGD(LOG_TAG, "rknetwork SetApModeOff start ...\n");
    // check AP stat
    error = IsHotspotActive();
    if (error == WIFI_HOTSPOT_ACTIVE)
    {
        LZ_HARDWARE_LOGD(LOG_TAG, "rknetwork AP is active, disable now...\n");
        error = DisableHotspot();
        if (error == WIFI_SUCCESS)
        {
            LZ_HARDWARE_LOGD(LOG_TAG, "rknetwork disable AP success\n");
        }
        else
        {
            LZ_HARDWARE_LOGD(LOG_TAG, "rknetwork disable AP fail, please disable ap, error: %d\n", error);
            goto end;
        }
    }
    else
    {
        LZ_HARDWARE_LOGD(LOG_TAG, "rknetwork AP is inactive\n");
    }
    
    LZ_HARDWARE_LOGD(LOG_TAG, "rknetwork SetApModeOff end ...\n");
    m_wml.ap_on = false;
    if (!m_wml.sta_on)
    {
        FlashSetResidentFlag(0);
    }
    
end:
    LOS_MuxPost(m_wml.muxlock);
    return error;
    
}

WifiErrorCode SetWifiModeOff()
{
    if (!m_wml.init)
    {
        m_wml.init = true;
        LOS_MuxCreate(&m_wml.muxlock);
    }
    LOS_MuxPend(m_wml.muxlock, MUX_LOCK_TO_TIME);
    
    WifiErrorCode error;
    // check wifi stat
    int ret = IsWifiActive();
    if (ret == WIFI_STATE_AVALIABLE)
    {
        LZ_HARDWARE_LOGD(LOG_TAG, "rknetwork wifi is active, disable now...\n");
        error = DisableWifi();
        if (error == WIFI_SUCCESS)
        {
            LZ_HARDWARE_LOGD(LOG_TAG, "rknetwork disable wifi success\n");
        }
        else
        {
            LZ_HARDWARE_LOGD(LOG_TAG, "rknetwork disable wifi fail, please disable wifi, error: %d\n", error);
            goto end;
        }
    }
    else
    {
        LZ_HARDWARE_LOGD(LOG_TAG, "rknetwork wifi is inactive\n");
    }
    
    m_wml.sta_on = false;
    if (!m_wml.ap_on)
    {
        FlashSetResidentFlag(0);
    }
end:
    LOS_MuxPost(m_wml.muxlock);
    
    return error;
}

static WifiErrorCode SetWifiScan()
{
#if WIFI_SCAN_ON
    WifiErrorCode error;
    WifiScanInfo *infoList;
    unsigned int retry = 15;
    unsigned int size = WIFI_SCAN_HOTSPOT_LIMIT;
    
    error = Scan();
    if (error != WIFI_SUCCESS)
    {
        LZ_HARDWARE_LOGD(LOG_TAG, "rknetwork Scan error: %d\n", error);
        return error;
    }
    
    LZ_HARDWARE_LOGD(LOG_TAG, "rknetwork Scan done\n");
    
    infoList = malloc(sizeof(WifiScanInfo) * WIFI_SCAN_HOTSPOT_LIMIT);
    while (retry)
    {
        error = GetScanInfoList(infoList, &size);
        if (error != WIFI_SUCCESS || size == 0)
        {
            LOS_TaskDelay(1000);
            retry--;
            continue;
        }
        
        LZ_HARDWARE_LOGD(LOG_TAG, "rknetwork GetScanResult done\n");
        goto scan_done;
    }
    
    free(infoList);
    return;
    
scan_done:
    if (size > 0)
    {
        LZ_HARDWARE_LOGD(LOG_TAG, "rknetwork BSSID    ROUTE_SSID    RSSI    Channel\n");
        LZ_HARDWARE_LOGD(LOG_TAG, "========================================\n");
        for (int i = 0; i < size; i++)
        {
            char bssid[18];
            char ssid[33];
            sprintf(bssid, "%02x:%02x:%02x:%02x:%02x:%02x",
                    infoList[i].bssid[0],
                    infoList[i].bssid[1],
                    infoList[i].bssid[2],
                    infoList[i].bssid[3],
                    infoList[i].bssid[4],
                    infoList[i].bssid[5]);
            sprintf(ssid, "%-32s", infoList[i].ssid);
            LZ_HARDWARE_LOGD(LOG_TAG, "rknetwork %s    %s    %d    %u\n",
                             bssid,
                             ssid,
                             infoList[i].rssi,
                             infoList[i].frequency);
            if (strncmp(ssid, g_wificonfig.ssid) == 0)
            {
                snprintf(g_wificonfig.bssid, sizeof(g_wificonfig.bssid), "%s", bssid);
                LZ_HARDWARE_LOGD(LOG_TAG, "rknetwork g_wificonfig.bssid: %s\n", g_wificonfig.bssid);
            }
        }
        LZ_HARDWARE_LOGD(LOG_TAG, "========================================\n");
    }
    free(infoList);
    return error;
#endif  /*WIFI_SCAN_ON*/
    return WIFI_SUCCESS;
}

WifiErrorCode SetWifiModeOn()
{
    if (!m_wml.init)
    {
        m_wml.init = true;
        LOS_MuxCreate(&m_wml.muxlock);
    }
    LOS_MuxPend(m_wml.muxlock, MUX_LOCK_TO_TIME);
    
    WifiErrorCode error;
    int netId = 0;
    WifiDeviceConfig config = {0};
    unsigned char temp[WIFI_MAX_SN_LEN] = {0};

    if (LZ_HARDWARE_SUCCESS == VendorGet(VENDOR_ID_SN, (unsigned char *)temp, WIFI_MAX_SN_LEN))
    {
        LZ_HARDWARE_LOGD(LOG_TAG, "sn:%s", temp);
    }

    memset(&config, 0, sizeof(WifiDeviceConfig));
    memset(temp, 0, sizeof(temp));
    if (LZ_HARDWARE_SUCCESS == VendorGet(VENDOR_ID_WIFI_ROUTE_SSID, (unsigned char *)temp, WIFI_MAX_SN_LEN))
    {
        memcpy(config.ssid, temp, sizeof(config.ssid));
        LZ_HARDWARE_LOGD(LOG_TAG, "ssid:%s", config.ssid);
        memset(temp, 0, sizeof(temp));
        VendorGet(VENDOR_ID_WIFI_ROUTE_PASSWD, (unsigned char *)temp, WIFI_MAX_SN_LEN);
        memcpy(config.preSharedKey, temp, sizeof(config.preSharedKey));
        LZ_HARDWARE_LOGD(LOG_TAG, "key:%s", config.preSharedKey);
    }
    else
    {
        set_default_wifi_config();
        memcpy_s(config.ssid, sizeof(config.ssid), ROUTE_SSID, sizeof(ROUTE_SSID));
        memcpy_s(config.preSharedKey, sizeof(config.preSharedKey), ROUTE_PASSWORD, sizeof(ROUTE_PASSWORD));
    }
    
    LZ_HARDWARE_LOGD(LOG_TAG, "rknetwork SetWifiModeOn\n");
    LZ_HARDWARE_LOGD(LOG_TAG, "rknetwork g_wificonfig.ssid %s\n", g_wificonfig.ssid);
    LZ_HARDWARE_LOGD(LOG_TAG, "rknetwork g_wificonfig.psk %s\n", g_wificonfig.psk);
    error = EnableWifi();
    if (error != WIFI_SUCCESS)
    {
        LZ_HARDWARE_LOGE(LOG_TAG, "rknetwork EnableWifi error: %d\n", error);
        goto end;
    }
    
    FlashSetResidentFlag(1);
    m_wml.sta_on = true;
    
    LZ_HARDWARE_LOGD(LOG_TAG, "rknetwork EnableWifi done\n");
    
    SetWifiScan();
    LZ_HARDWARE_LOGD(LOG_TAG, "rknetwork SetWifiScan after g_wificonfig.bssid: %s\n", g_wificonfig.bssid);
    
    config.freq = 1;
    config.securityType = WIFI_SEC_TYPE_PSK;
    config.wapiPskType = WIFI_PSK_TYPE_ASCII;
    
    // memcpy_s(config.ssid, WIFI_MAX_SSID_LEN, g_wificonfig.ssid, sizeof(g_wificonfig.ssid));
    // memcpy_s(config.bssid, WIFI_MAC_LEN, g_wificonfig.bssid, sizeof(g_wificonfig.bssid));
    // memcpy_s(config.preSharedKey, WIFI_MAX_KEY_LEN, g_wificonfig.psk, sizeof(g_wificonfig.psk));
    
    if (WifiConnect((unsigned char *)config.ssid, (unsigned char *)config.preSharedKey) != WIFI_SUCCESS)
    {
        LZ_HARDWARE_LOGE(LOG_TAG, "WiFi connect failed.");
        error = ERROR_WIFI_UNKNOWN;
        goto end;
    }
    
    LZ_HARDWARE_LOGI(LOG_TAG, "ConnectTo (%s) done", config.ssid);
    
    WifiLinkedInfo info;
    int gw, netmask;
    memset(&info, 0, sizeof(WifiLinkedInfo));
    unsigned int retry = 15;
    error = ERROR_WIFI_INVALID_ARGS;
    struct in_addr addr;
    while (retry)
    {
        if (GetLinkedInfo(&info) == WIFI_SUCCESS)
        {
            if (info.connState == WIFI_CONNECTED)
            {
                if (info.ipAddress != 0)
                {
                    addr.s_addr = info.ipAddress;
                    LZ_HARDWARE_LOGD(LOG_TAG, "rknetwork IP (%s)", inet_ntoa(addr));
                    if (WIFI_SUCCESS == GetLocalWifiGw(&gw))
                    {
                        addr.s_addr = gw;
                        LZ_HARDWARE_LOGD(LOG_TAG, "network GW (%s)", inet_ntoa(addr));
                    }
                    if (WIFI_SUCCESS == GetLocalWifiNetmask(&netmask))
                    {
                        addr.s_addr = netmask;
                        LZ_HARDWARE_LOGD(LOG_TAG, "network NETMASK (%s)", inet_ntoa(addr));
                    }
                    if (WIFI_SUCCESS == SetLocalWifiGw(&gw))
                    {
                        LZ_HARDWARE_LOGD(LOG_TAG, "set network GW");
                    }
                    if (WIFI_SUCCESS == GetLocalWifiGw(&gw))
                    {
                        addr.s_addr = gw;
                        LZ_HARDWARE_LOGD(LOG_TAG, "network GW (%s)", inet_ntoa(addr));
                    }
                    if (WIFI_SUCCESS == GetLocalWifiNetmask(&netmask))
                    {
                        addr.s_addr = netmask;
                        LZ_HARDWARE_LOGD(LOG_TAG, "network NETMASK (%s)", inet_ntoa(addr));
                    }
                    error = WIFI_SUCCESS;
                    goto end;
                }
            }
        }
        
        LOS_Msleep(1000);
        // LOS_TaskDelay(1000);
        retry--;
    }
    
end:
    LOS_MuxPost(m_wml.muxlock);
    return error;
}


static void TaskConfigApModeEntry()
{
    SetWifiModeOff();
    SetApModeOn();
}

static void TaskConfigWifiModeEntry()
{
    printf("%s start ....\n", __FUNCTION__);

    set_wifi_config_route_ssid(printf,   (unsigned char *)"沐梵民宿");     // 路由的WiFi名称
    set_wifi_config_route_passwd(printf, (unsigned char *)"MF123456");    // 路由器WiFi密码

    TaskConfigNetwork();
}


UINT32 TaskConfigApMode(VOID)
{
    UINT32  ret;
    TSK_INIT_PARAM_S task = { 0 };
    
    printf("%s start\r\n", __FUNCTION__);
    task.pfnTaskEntry = (TSK_ENTRY_FUNC)TaskConfigApModeEntry;
    task.uwStackSize  = OS_TASK_STACK_SIZE;
    task.pcName       = "taskConfigApModeEntry";
    task.usTaskPrio   = 8;
    ret = LOS_TaskCreate(&g_apTask, &task);
    if (ret != LOS_OK)
    {
        LZ_HARDWARE_LOGE(LOG_TAG, "rknetwork LOS_TaskCreate taskConfigApModeEntry error: %d\n", ret);
        return ret;
    }
    
    return LOS_OK;
}


UINT32 TaskConfigWifiMode(VOID)
{
    UINT32  ret;
    TSK_INIT_PARAM_S task = { 0 };
    
    printf("%s start\r\n", __FUNCTION__);
    task.pfnTaskEntry = (TSK_ENTRY_FUNC)TaskConfigWifiModeEntry;
    task.uwStackSize  = OS_TASK_STACK_SIZE;
    task.pcName       = "taskConfigWifiModeEntry";
    task.usTaskPrio   = 15;
    ret = LOS_TaskCreate(&g_wifiTask, &task);
    if (ret != LOS_OK)
    {
        LZ_HARDWARE_LOGE(LOG_TAG, "rknetwork LOS_TaskCreate taskConfigWifiModeEntry error: %d\n", ret);
        return ret;
    }
    
    return LOS_OK;
}


UINT32 ExternalTaskConfigNetwork(VOID)
{
    UINT32  ret;
    wifi_config_t wifi = {0};
    
    get_wifi_config(printf, &wifi);
    if (strcasecmp(wifi.mode, "ap") == 0)
    {
        ret = TaskConfigApMode();
    }
    else
    {
        ret = TaskConfigWifiMode();
    }
    
    return ret;
}

void TaskReconnectWifi(VOID)
{
    LOS_TaskLock();
    SetWifiModeOn();
    LOS_TaskUnlock();
}

bool IsWifiConnected(void)
{
    WifiLinkedInfo info;
    (void)memset_s(&info, sizeof(WifiLinkedInfo), 0, sizeof(WifiLinkedInfo));

    if (GetLinkedInfo(&info) == WIFI_SUCCESS) {
        if (info.connState == WIFI_CONNECTED) {
            return true;
        }
    }
    return false;
}

#ifdef __cplusplus
#if __cplusplus
}
#endif /* __cpluscplus */
#endif /* __cpluscplus */
