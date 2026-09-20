// -[DLWTcpTunnel setupNetIf] @ 0x1000b9308 size=0x18c
void __cdecl -[DLWTcpTunnel setupNetIf](DLWTcpTunnel *self, SEL a2)
{
  __int64 v3; // x20
  tcp_pcb *v4; // x0
  __int64 v5; // x21
  tcp_pcb *v6; // x0
  DLWLogger *v7; // x19
  _QWORD v8[2]; // [xsp+0h] [xbp-40h] BYREF
  int v9; // [xsp+10h] [xbp-30h]
  int v10; // [xsp+14h] [xbp-2Ch] BYREF
  int v11; // [xsp+18h] [xbp-28h] BYREF
  int v12; // [xsp+1Ch] [xbp-24h] BYREF

  v12 = 16782022;
  v10 = 0;
  v11 = 0xFFFFFF;
  if ( netif_add(&self->tunif, &v12, &v11, &v10, self, sub_1000B9494, sub_1000B94C4) )
  {
    netif_set_up(&self->tunif);
    netif_set_link_up(&self->tunif);
    netif_set_pretend_tcp(&self->tunif, 1);
    netif_set_default(&self->tunif);
    v8[0] = 0;
    v8[1] = 0;
    v9 = 0;
    inet_pton(30, "2001:c0a8:2b01::1", v8);
    netif_ip6_addr_set(&self->tunif, 0, v8);
    netif_ip6_addr_set_state(&self->tunif, 0, 16);
    v3 = tcp_new_ip_type(0);
    tcp_arg(v3, self);
    tcp_listen_on_netif(v3, &self->tunif);
    v4 = (tcp_pcb *)tcp_listen_with_backlog(v3, 255);
    self->listener = v4;
    tcp_accept(v4, sub_1000B94FC);
    v5 = tcp_new_ip_type(6);
    tcp_listen_on_netif(v5, &self->tunif);
    tcp_arg(v5, self);
    v6 = (tcp_pcb *)tcp_listen_with_backlog(v5, 255);
    self->listener6 = v6;
    tcp_accept(v6, sub_1000B94FC);
  }
  else if ( byte_100804E10 == 1 )
  {
    v7 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    -[DLWLogger log:format:](v7, "log:format:", 0, CFSTR("tcp tunnel netif_add failed"));
    objc_release(v7);
  }
}