// -[DLWMessageContext init] @ 0x100155038
DLWMessageContext *__cdecl -[DLWMessageContext init](DLWMessageContext *self, SEL a2)
{
  DLWMessageContext *v2; // x0
  DLWMessageContext *v3; // x19
  DLWMessageChannel *v4; // x0
  DLWMessageChannel *tunnelChannel; // x8
  objc_super v7; // [xsp+0h] [xbp-20h] BYREF

  v7.receiver = self;
  v7.super_class = (Class)&OBJC_CLASS___DLWMessageContext;
  v2 = -[DLWMessageContext init](&v7, "init");
  v3 = v2;
  if ( v2 )
  {
    v2->_queuedMessageSequence = 0;
    v4 = -[DLWMessageChannel initWithIdentifier:](
           objc_alloc(&OBJC_CLASS___DLWMessageChannel),
           "initWithIdentifier:",
           CFSTR("tunnel"));
    tunnelChannel = v3->_tunnelChannel;
    v3->_tunnelChannel = v4;
    objc_release(tunnelChannel);
  }
  return v3;
}
