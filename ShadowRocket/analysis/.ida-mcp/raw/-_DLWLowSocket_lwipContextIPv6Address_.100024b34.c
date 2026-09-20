// -[DLWLowSocket lwipContextIPv6Address] @ 0x100024b34 size=0x48
id __cdecl -[DLWLowSocket lwipContextIPv6Address](DLWLowSocket *self, SEL a2)
{
  NSData *v3; // x0

  if ( -[DLWLowSocket supportsIPv6](self, "supportsIPv6") )
    v3 = objc_retainAutoreleasedReturnValue(+[NSData dataWithBytes:length:](&OBJC_CLASS___NSData, "dataWithBytes:length:", &self->server_ip6, 16));
  else
    v3 = 0;
  return objc_autoreleaseReturnValue(v3);
}