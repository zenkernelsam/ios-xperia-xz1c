// -[DLWLowSocket lwipContextIPv4Address] @ 0x100024aec size=0x48
id __cdecl -[DLWLowSocket lwipContextIPv4Address](DLWLowSocket *self, SEL a2)
{
  NSData *v3; // x0

  if ( -[DLWLowSocket supportsIPv4](self, "supportsIPv4") )
    v3 = objc_retainAutoreleasedReturnValue(+[NSData dataWithBytes:length:](&OBJC_CLASS___NSData, "dataWithBytes:length:", &self->server_ip, 4));
  else
    v3 = 0;
  return objc_autoreleaseReturnValue(v3);
}