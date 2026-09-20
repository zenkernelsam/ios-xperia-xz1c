// -[DLWLwipContext teardownNetif] @ 0x1001aa758
void __cdecl -[DLWLwipContext teardownNetif](DLWLwipContext *self, SEL a2)
{
  if ( self->_netifAdded )
  {
    netif_set_down(&self->_netif, a2);
    netif_set_link_down(&self->_netif);
    netif_remove(&self->_netif);
    *(_QWORD *)&self->_netif.hwaddr[4] = 0;
    *(_OWORD *)&self->_netif.state = 0u;
    *(_OWORD *)&self->_netif.linkoutput = 0u;
    *(_OWORD *)&self->_netif.input = 0u;
    *((_OWORD *)&self->_netif.ip6_addr[2].u_addr.ip4 + 1) = 0u;
    *(_OWORD *)self->_netif.ip6_addr[2].u_addr.ip6.addr = 0u;
    *(_OWORD *)(&self->_netif.ip6_addr[1].u_addr.ip4 + 2) = 0u;
    *((_OWORD *)&self->_netif.ip6_addr[0].u_addr.ip4 + 1) = 0u;
    *(_OWORD *)self->_netif.ip6_addr[0].u_addr.ip6.addr = 0u;
    *(_OWORD *)(&self->_netif.gw.u_addr.ip4 + 2) = 0u;
    *((_OWORD *)&self->_netif.netmask.u_addr.ip4 + 1) = 0u;
    *(_OWORD *)self->_netif.netmask.u_addr.ip6.addr = 0u;
    *(_OWORD *)(&self->_netif.ip_addr.u_addr.ip4 + 2) = 0u;
    *(_OWORD *)&self->_netif.next = 0u;
    self->_netifAdded = 0;
  }
}
