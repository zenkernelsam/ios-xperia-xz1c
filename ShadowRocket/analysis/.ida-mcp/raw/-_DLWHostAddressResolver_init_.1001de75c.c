// -[DLWHostAddressResolver init] @ 0x1001de75c
DLWHostAddressResolver *__cdecl -[DLWHostAddressResolver init](DLWHostAddressResolver *self, SEL a2)
{
  DLWHostAddressResolver *v2; // x19
  dispatch_queue_t v3; // x0
  OS_dispatch_queue *queue; // x8
  __int64 v5; // x1
  __int64 v6; // x0
  DLWTunnelControlChannel *controlChannel; // x8
  objc_super v9; // [xsp+0h] [xbp-20h] BYREF

  v9.receiver = self;
  v9.super_class = (Class)&OBJC_CLASS___DLWHostAddressResolver;
  v2 = -[DLWHostAddressResolver init](&v9, "init");
  if ( v2 )
  {
    v3 = dispatch_queue_create("DLWHostAddressResolver.queue", 0);
    queue = v2->_queue;
    v2->_queue = (OS_dispatch_queue *)v3;
    objc_release(queue);
    v6 = objc_opt_new(&OBJC_CLASS___DLWTunnelControlChannel, v5);
    controlChannel = v2->_controlChannel;
    v2->_controlChannel = (DLWTunnelControlChannel *)v6;
    objc_release(controlChannel);
  }
  return v2;
}
