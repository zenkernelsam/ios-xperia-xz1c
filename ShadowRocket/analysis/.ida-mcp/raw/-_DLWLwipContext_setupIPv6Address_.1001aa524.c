// -[DLWLwipContext setupIPv6Address] @ 0x1001aa524
void __cdecl -[DLWLwipContext setupIPv6Address](DLWLwipContext *self, SEL a2)
{
  _QWORD v3[2]; // [xsp+8h] [xbp-28h] BYREF
  int v4; // [xsp+18h] [xbp-18h]

  v3[0] = 0;
  v3[1] = 0;
  v4 = 0;
  if ( (void *)-[NSData length](self->_IPv6Address, "length") == (void *)20 )
    -[NSData getBytes:length:](self->_IPv6Address, "getBytes:length:", v3, 20);
  else
    inet_pton(30, (const char *)objc_msgSend(CFSTR("fd00:1234:ffff::10"), "UTF8String"), v3);
  netif_ip6_addr_set(&self->_netif, 0, v3);
  netif_ip6_addr_set_state(&self->_netif, 0, 16);
}
