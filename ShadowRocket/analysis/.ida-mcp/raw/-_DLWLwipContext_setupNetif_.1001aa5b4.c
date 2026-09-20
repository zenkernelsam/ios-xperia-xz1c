// -[DLWLwipContext setupNetif] @ 0x1001aa5b4
void __cdecl -[DLWLwipContext setupNetif](DLWLwipContext *self, SEL a2)
{
  DLWLogger *v3; // x19
  int v4; // [xsp+4h] [xbp-1Ch] BYREF
  int v5; // [xsp+8h] [xbp-18h] BYREF
  _BYTE v6[4]; // [xsp+Ch] [xbp-14h] BYREF

  if ( !self->_netifAdded )
  {
    -[DLWLwipContext IPv4Address:](self, "IPv4Address:", v6);
    v4 = 0;
    v5 = -1;
    if ( netif_add(&self->_netif, v6, &v5, &v4, self, sub_1001AA690, sub_1001AA720) )
    {
      netif_set_up(&self->_netif);
      netif_set_link_up(&self->_netif);
      netif_set_pretend_tcp(&self->_netif, 1);
      -[DLWLwipContext setupIPv6Address](self, "setupIPv6Address");
      self->_netifAdded = 1;
    }
    else if ( byte_100804E10 == 1 )
    {
      v3 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      -[DLWLogger log:format:](v3, "log:format:", 0, CFSTR("lwip context netif_add failed"));
      objc_release(v3);
    }
  }
}
