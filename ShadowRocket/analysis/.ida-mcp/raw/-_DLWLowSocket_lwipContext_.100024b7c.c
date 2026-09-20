// -[DLWLowSocket lwipContext] @ 0x100024b7c size=0xa8
DLWLwipContext *__cdecl -[DLWLowSocket lwipContext](DLWLowSocket *self, SEL a2)
{
  DLWLwipContext *lwipContext; // x0
  DLWLwipContext *v4; // x20
  id v5; // x21
  id v6; // x22
  DLWLwipContext *v7; // x0
  DLWLwipContext *v8; // x8

  lwipContext = self->_lwipContext;
  if ( !lwipContext )
  {
    v4 = objc_alloc(&OBJC_CLASS___DLWLwipContext);
    v5 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket lwipContextIPv4Address](self, "lwipContextIPv4Address"));
    v6 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket lwipContextIPv6Address](self, "lwipContextIPv6Address"));
    v7 = -[DLWLwipContext initWithOutputDelegate:IPv4Address:IPv6Address:mtu:](
           v4,
           "initWithOutputDelegate:IPv4Address:IPv6Address:mtu:",
           self,
           v5,
           v6,
           -[DLWLowSocket mtu](self, "mtu"));
    v8 = self->_lwipContext;
    self->_lwipContext = v7;
    objc_release(v8);
    objc_release(v6);
    objc_release(v5);
    lwipContext = self->_lwipContext;
  }
  return objc_retainAutoreleaseReturnValue(lwipContext);
}