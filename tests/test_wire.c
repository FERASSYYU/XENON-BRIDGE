#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "../src/core/xb_wire.h"

static void put_be16(uint8_t *p, uint16_t v) { p[0]=(uint8_t)(v>>8); p[1]=(uint8_t)v; }
static void put_le32(uint8_t *p, uint32_t v) { p[0]=(uint8_t)v; p[1]=(uint8_t)(v>>8); p[2]=(uint8_t)(v>>16); p[3]=(uint8_t)(v>>24); }

static void test_ethernet_vlan(void)
{
    uint8_t f[32] = {0}; xb_ether_view v;
    put_be16(f+12,0x8100); put_be16(f+16,0x88A8); put_be16(f+20,0x0800);
    assert(xb_parse_ethernet(f,24,&v)==XB_WIRE_OK);
    assert(v.ether_type==0x0800 && v.payload_offset==22 && v.vlan_tags==2);
    assert(xb_parse_ethernet(f,21,&v)==XB_WIRE_TRUNCATED);
    put_be16(f+20,0x8100); put_be16(f+24,0x8100);
    assert(xb_parse_ethernet(f,28,&v)==XB_WIRE_UNSUPPORTED);
    assert(xb_parse_ethernet(NULL,24,&v)==XB_WIRE_MALFORMED);
}

static void test_ipv4_udp(void)
{
    uint8_t p[32] = {0}; xb_ipv4_view ip; xb_udp_view udp;
    p[0]=0x45; put_be16(p+2,32); put_be16(p+4,0x1234); p[8]=64; p[9]=17;

    p[12]=192; p[13]=0; p[14]=2; p[15]=1; p[16]=198; p[17]=51; p[18]=100; p[19]=2;
    put_be16(p+10, xb_checksum16(p,20));
    put_be16(p+20,68); put_be16(p+22,67); put_be16(p+24,12);
    assert(xb_parse_ipv4(p,sizeof p,1,&ip)==XB_WIRE_OK);
    assert(ip.protocol==17 && ip.payload_offset==20 && ip.payload_bytes==12);
    assert(xb_parse_udp(p+20,ip.payload_bytes,&udp)==XB_WIRE_OK);
    assert(!xb_ipv4_is_fragmented(&ip));
    assert(udp.source_port==68 && udp.destination_port==67 && udp.payload_bytes==4);
    assert(xb_parse_udp(p+20,7,&udp)==XB_WIRE_TRUNCATED);
    p[0]=0x44; assert(xb_parse_ipv4(p,sizeof p,0,&ip)==XB_WIRE_MALFORMED);
    p[0]=0x45; put_be16(p+2,19); assert(xb_parse_ipv4(p,sizeof p,0,&ip)==XB_WIRE_MALFORMED);
    put_be16(p+2,32); put_be16(p+6,0x8000); assert(xb_parse_ipv4(p,sizeof p,0,&ip)==XB_WIRE_MALFORMED);
    put_be16(p+6,0x2000); assert(xb_parse_ipv4(p,sizeof p,0,&ip)==XB_WIRE_OK && xb_ipv4_is_fragmented(&ip));
    put_be16(p+6,0);
    put_be16(p+2,40); assert(xb_parse_ipv4(p,sizeof p,0,&ip)==XB_WIRE_TRUNCATED);
    put_be16(p+2,32); p[8]=0; assert(xb_parse_ipv4(p,sizeof p,1,&ip)==XB_WIRE_MALFORMED);
}

static void test_rndis(void)
{
    uint8_t m[64] = {0}; xb_rndis_view v;
    put_le32(m,1); put_le32(m+4,48); put_le32(m+8,36); put_le32(m+12,4);
    m[44]=1; m[45]=2; m[46]=3; m[47]=4;
    assert(xb_parse_rndis_packet(m,sizeof m,&v)==XB_WIRE_OK);
    assert(v.data==m+44 && v.length==4 && v.data[3]==4);
    put_le32(m+8,UINT32_MAX); assert(xb_parse_rndis_packet(m,sizeof m,&v)==XB_WIRE_MALFORMED);
    put_le32(m+8,36); put_le32(m+12,UINT32_MAX); assert(xb_parse_rndis_packet(m,sizeof m,&v)==XB_WIRE_MALFORMED);
    put_le32(m+12,4); put_le32(m+4,43); assert(xb_parse_rndis_packet(m,sizeof m,&v)==XB_WIRE_MALFORMED);
    put_le32(m+4,48); put_le32(m+12,0); assert(xb_parse_rndis_packet(m,sizeof m,&v)==XB_WIRE_MALFORMED);
    put_le32(m+12,4);
    put_le32(m+4,80); assert(xb_parse_rndis_packet(m,sizeof m,&v)==XB_WIRE_TRUNCATED);
    put_le32(m,2); assert(xb_parse_rndis_packet(m,sizeof m,&v)==XB_WIRE_UNSUPPORTED);
}

static void test_dhcp_options(void)
{
    uint8_t d[248] = {0}; xb_bytes_view v;
    d[236]=99; d[237]=130; d[238]=83; d[239]=99;
    d[240]=0; d[241]=53; d[242]=1; d[243]=2; d[244]=255;
    assert(xb_dhcp_find_option(d,sizeof d,53,&v)==XB_WIRE_OK);
    assert(v.length==1 && v.data[0]==2);
    assert(xb_dhcp_find_option(d,sizeof d,54,&v)==XB_WIRE_NOT_FOUND);
    d[242]=8; assert(xb_dhcp_find_option(d,244,53,&v)==XB_WIRE_TRUNCATED);
    d[242]=1; d[239]=0; assert(xb_dhcp_find_option(d,sizeof d,53,&v)==XB_WIRE_MALFORMED);
}

static void test_dns_names(void)
{
    uint8_t d[64] = {0}; size_t next=999;
    d[0]=3; d[1]='w'; d[2]='w'; d[3]='w'; d[4]=7;
    memcpy(d+5,"example",7); d[12]=3; memcpy(d+13,"com",3); d[16]=0;
    assert(xb_dns_skip_name(d,17,0,&next)==XB_WIRE_OK && next==17);
    d[17]=0xC0; d[18]=0; assert(xb_dns_skip_name(d,19,17,&next)==XB_WIRE_OK && next==19);
    d[17]=0xC0; d[18]=17; assert(xb_dns_skip_name(d,19,17,&next)==XB_WIRE_MALFORMED);
    d[17]=0x40; assert(xb_dns_skip_name(d,19,17,&next)==XB_WIRE_MALFORMED);
    assert(xb_dns_skip_name(d,0,0,&next)==XB_WIRE_TRUNCATED);
}


static void test_usb_descriptors(void)
{
    uint8_t stream[]={7,5,0x81,2,0x00,0x02,0};
    xb_usb_descriptor_view d; xb_usb_endpoint_view ep;
    assert(xb_usb_next_descriptor(stream,sizeof stream,0,&d)==XB_WIRE_OK);
    assert(d.length==7 && d.descriptor_type==5 && d.bytes==stream);
    assert(xb_usb_parse_endpoint(d.bytes,d.length,&ep)==XB_WIRE_OK);
    assert(ep.address==0x81 && ep.max_packet_size==512 && ep.attributes==2);
    assert(xb_usb_next_descriptor(stream,sizeof stream,7,&d)==XB_WIRE_NOT_FOUND);
    assert(xb_usb_next_descriptor(stream,sizeof stream,6,&d)==XB_WIRE_TRUNCATED);
    stream[0]=1; assert(xb_usb_next_descriptor(stream,sizeof stream,0,&d)==XB_WIRE_MALFORMED);
    stream[0]=7; stream[2]=0x80; assert(xb_usb_parse_endpoint(stream,7,&ep)==XB_WIRE_MALFORMED);
    stream[2]=0x81; stream[4]=0; stream[5]=0; assert(xb_usb_parse_endpoint(stream,7,&ep)==XB_WIRE_MALFORMED);
    stream[4]=0; stream[5]=2; stream[3]=2; assert(xb_usb_parse_endpoint(stream,7,&ep)==XB_WIRE_OK);
    stream[0]=9; assert(xb_usb_parse_endpoint(stream,7,&ep)==XB_WIRE_TRUNCATED); stream[0]=7;
    stream[4]=0; stream[5]=0x18; assert(xb_usb_parse_endpoint(stream,7,&ep)==XB_WIRE_MALFORMED);
}

static void test_rndis_query_complete(void)
{
    uint8_t m[32]={0}; xb_rndis_query_view q;
    put_le32(m,UINT32_C(0x80000004)); put_le32(m+4,28);
    put_le32(m+12,0); put_le32(m+16,4); put_le32(m+20,4);
    m[24]=0x11; m[25]=0x22; m[26]=0x33; m[27]=0x44;
    assert(xb_parse_rndis_query_complete(m,sizeof m,&q)==XB_WIRE_OK);
    assert(q.status==0 && q.information_length==4 && q.information==m+24 && q.information[3]==0x44);
    put_le32(m+20,UINT32_MAX); assert(xb_parse_rndis_query_complete(m,sizeof m,&q)==XB_WIRE_MALFORMED);
    put_le32(m+20,4); put_le32(m+16,UINT32_MAX); assert(xb_parse_rndis_query_complete(m,sizeof m,&q)==XB_WIRE_MALFORMED);
    put_le32(m+16,0); put_le32(m+4,23); assert(xb_parse_rndis_query_complete(m,sizeof m,&q)==XB_WIRE_MALFORMED);
}

static uint32_t rng_state=0xC001D00Du;
static uint32_t next_random(void) { rng_state^=rng_state<<13; rng_state^=rng_state>>17; rng_state^=rng_state<<5; return rng_state; }
static void test_random_malformed_inputs(void)
{
    uint8_t b[512]; unsigned n,i;
    for(n=0;n<20000u;++n) {
        size_t len=(size_t)(next_random()%sizeof b);
        xb_ether_view e; xb_ipv4_view ip; xb_udp_view u; xb_rndis_view r;
        xb_bytes_view d; xb_usb_descriptor_view ud; xb_usb_endpoint_view ue;
        xb_rndis_query_view rq; size_t next;
        for(i=0;i<sizeof b;++i) b[i]=(uint8_t)next_random();
        (void)xb_parse_ethernet(b,len,&e);
        (void)xb_parse_ipv4(b,len,1,&ip);
        (void)xb_parse_udp(b,len,&u);
        (void)xb_parse_rndis_packet(b,len,&r);
        (void)xb_parse_rndis_query_complete(b,len,&rq);
        (void)xb_usb_next_descriptor(b,len,0,&ud);
        (void)xb_usb_parse_endpoint(b,len,&ue);
        (void)xb_dhcp_find_option(b,len,53,&d);
        (void)xb_dns_skip_name(b,len,0,&next);
    }
}

int main(void)
{
    test_ethernet_vlan(); test_ipv4_udp(); test_rndis();
    test_dhcp_options(); test_dns_names(); test_usb_descriptors();
    test_rndis_query_complete(); test_random_malformed_inputs();
    puts("wire protocol tests: 8 groups passed (including 20,000 malformed-input rounds)");
    return 0;
}
