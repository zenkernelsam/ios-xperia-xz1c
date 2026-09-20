// -[DLWMessageContext pingChannel] @ 0x1001550ac
DLWMessageChannel *__cdecl -[DLWMessageContext pingChannel](DLWMessageContext *self, SEL a2)
{
  DLWMessageChannel *pingChannel; // x0
  DLWMessageChannel *v4; // x0
  DLWMessageChannel *v5; // x8

  pingChannel = self->_pingChannel;
  if ( !pingChannel )
  {
    v4 = -[DLWMessageChannel initWithIdentifier:](
           objc_alloc(&OBJC_CLASS___DLWMessageChannel),
           "initWithIdentifier:",
           CFSTR("ping"));
    v5 = self->_pingChannel;
    self->_pingChannel = v4;
    objc_release(v5);
    pingChannel = self->_pingChannel;
  }
  return objc_retainAutoreleaseReturnValue(pingChannel);
}
