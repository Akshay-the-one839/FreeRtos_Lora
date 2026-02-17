#include "lwip/udp.h"
#include "lwip/ip_addr.h"
#include "esp_log.h"

static const char *TAG = "DNS";
static struct udp_pcb *dns_pcb = NULL;

static void dns_recv_cb(void *arg,
                        struct udp_pcb *pcb,
                        struct pbuf *p,
                        const ip_addr_t *addr,
                        u16_t port)
{
    if (!p) return;

    uint8_t *payload = (uint8_t *)p->payload;

    payload[2] |= 0x80;   // Response
    payload[3] |= 0x80;   // No error
    payload[7] = 1;       // Answer count

    int len = p->len;

    payload[len++] = 0xC0; payload[len++] = 0x0C;
    payload[len++] = 0x00; payload[len++] = 0x01;
    payload[len++] = 0x00; payload[len++] = 0x01;
    payload[len++] = 0x00; payload[len++] = 0x00;
    payload[len++] = 0x00; payload[len++] = 0x3C;
    payload[len++] = 0x00; payload[len++] = 0x04;
    payload[len++] = 192; payload[len++] = 168;
    payload[len++] = 4;   payload[len++] = 1;

    p->len = p->tot_len = len;
    udp_sendto(pcb, p, addr, port);
    pbuf_free(p);
}

void start_dns_server(void)
{
    dns_pcb = udp_new();
    udp_bind(dns_pcb, IP_ADDR_ANY, 53);
    udp_recv(dns_pcb, dns_recv_cb, NULL);  // ✅ FIXED
    ESP_LOGW(TAG, "DNS captive portal started");
}
