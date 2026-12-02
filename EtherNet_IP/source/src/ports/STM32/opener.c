#include <stdint.h>
#include "FreeRTOS.h"
#include "task.h"
#include "lwip/netif.h"
#include "lwip/ip4_addr.h"
#include "generic_networkhandler.h"
#include "opener_api.h"
#include "cipethernetlink.h"
#include "ciptcpipinterface.h"
#include "trace.h"
#include "networkconfig.h"
#include "doublylinkedlist.h"
#include "cipconnectionobject.h"
#include "xorshiftrandom.h"

#define OPENER_TASK_PRIORITY       (tskIDLE_PRIORITY + 2U)
#define OPENER_TASK_STACK_SIZE     2048U
#define OPENER_RETRY_DELAY_MS      250U

static TaskHandle_t opener_thread_id = NULL;
volatile int g_end_stack = 0;

static void opener_thread(void *argument);

/* Start the worker once. It waits for an address and restarts after link loss. */
void opener_init(struct netif *netif)
{
    if (netif == NULL || opener_thread_id != NULL)
        return;

    g_end_stack = 0;
    if (xTaskCreate(opener_thread, "OpENer", OPENER_TASK_STACK_SIZE, netif,
                    OPENER_TASK_PRIORITY, &opener_thread_id) != pdPASS)
    {
        opener_thread_id = NULL;
        OPENER_TRACE_ERR("Create OpENer task failed\r\n");
    }
}

static int interface_ready(const struct netif *netif)
{
    return netif_is_up(netif) && netif_is_link_up(netif) &&
           !ip4_addr_isany_val(*netif_ip4_addr(netif));
}

static void opener_thread(void *argument)
{
    struct netif *netif = (struct netif *)argument;
    uint8_t iface_mac[6];
    EipStatus status;

    while (!g_end_stack)
    {
        while (!g_end_stack && !interface_ready(netif))
            vTaskDelay(pdMS_TO_TICKS(OPENER_RETRY_DELAY_MS));
        if (g_end_stack)
            break;

        DoublyLinkedListInitialize(&connection_list,
                                   CipConnectionObjectListArrayAllocator,
                                   CipConnectionObjectListArrayFree);
        status = IfaceGetMacAddress(netif, iface_mac);
        if (status != kEipStatusOk)
            goto retry;

        uint32_t random_seed = (uint32_t)xTaskGetTickCount() ^ 0x9E3779B9U;
        for (int i = 0; i < 6; ++i)
        {
            random_seed = (random_seed << 5) | (random_seed >> 27);
            random_seed ^= iface_mac[i];
        }
        SetXorShiftSeed(random_seed ? random_seed : 0x6D2B79F5U);
        SetDeviceSerialNumber(123456789U);

        EipUint16 connection_id = (EipUint16)(xTaskGetTickCount() ^
            ((EipUint16)iface_mac[4] << 8) ^ iface_mac[5]);
        if (connection_id == 0)
            connection_id = 1;

        status = CipStackInit(connection_id);
        if (status != kEipStatusOk)
        {
            OPENER_TRACE_ERR("CipStackInit failed: %d\r\n", (int)status);
            ShutdownCipStack();
            goto retry;
        }

        CipEthernetLinkSetMac(iface_mac);
        GetHostName(netif, &g_tcpip.hostname);
        status = IfaceGetConfiguration(netif, &g_tcpip.interface_configuration);
        if (status != kEipStatusOk || !interface_ready(netif))
        {
            ShutdownCipStack();
            goto retry;
        }

        status = NetworkHandlerInitialize();
        if (status != kEipStatusOk)
        {
            OPENER_TRACE_ERR("NetworkHandlerInitialize failed: %d\r\n", (int)status);
            ShutdownCipStack();
            goto retry;
        }

        OPENER_TRACE_INFO("OpENer started, free heap: %u\r\n",
                          (unsigned int)xPortGetFreeHeapSize());
        while (!g_end_stack && interface_ready(netif) &&
               g_tcpip.interface_configuration.ip_address == netif_ip4_addr(netif)->addr &&
               g_tcpip.interface_configuration.network_mask == netif_ip4_netmask(netif)->addr &&
               g_tcpip.interface_configuration.gateway == netif_ip4_gw(netif)->addr)
        {
            status = NetworkHandlerProcessCyclic();
            if (status != kEipStatusOk)
            {
                OPENER_TRACE_ERR("OpENer network handler error\r\n");
                break;
            }
        }

        ShutdownCipStack();
        NetworkHandlerFinish();
        OPENER_TRACE_INFO("OpENer stopped; waiting for network\r\n");

retry:
        if (!g_end_stack)
            vTaskDelay(pdMS_TO_TICKS(OPENER_RETRY_DELAY_MS));
    }

    opener_thread_id = NULL;
    vTaskDelete(NULL);
}
