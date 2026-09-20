// +[DLWPacketTunnelProvider initialize] @ 0x10018622c size=0x40
void __cdecl +[DLWPacketTunnelProvider initialize](id a1, SEL a2)
{
  if ( (id)objc_opt_class(&OBJC_CLASS___DLWPacketTunnelProvider) == a1 )
    objc_msgSend(a1, "setupMemoryPressure");
}