// -[DLWPacketTunnelProvider controlDispatcher] @ 0x100186278 size=0x54
DLWTunnelControlDispatcher *__cdecl -[DLWPacketTunnelProvider controlDispatcher](DLWPacketTunnelProvider *self, SEL a2)
{
  DLWTunnelControlDispatcher *controlDispatcher; // x0
  DLWTunnelControlDispatcher *v4; // x0
  DLWTunnelControlDispatcher *v5; // x8

  controlDispatcher = self->_controlDispatcher;
  if ( !controlDispatcher )
  {
    v4 = -[DLWTunnelControlDispatcher initWithProvider:](
           objc_alloc(&OBJC_CLASS___DLWTunnelControlDispatcher),
           "initWithProvider:",
           self);
    v5 = self->_controlDispatcher;
    self->_controlDispatcher = v4;
    objc_release(v5);
    controlDispatcher = self->_controlDispatcher;
  }
  return objc_retainAutoreleaseReturnValue(controlDispatcher);
}