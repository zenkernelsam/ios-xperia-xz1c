// -[DLWTunnelControlChannel init] @ 0x1001dca20 size=0xb0
DLWTunnelControlChannel *__cdecl -[DLWTunnelControlChannel init](DLWTunnelControlChannel *self, SEL a2)
{
  id v2; // x19
  dispatch_queue_t v3; // x0
  void *v4; // x8
  NSMutableDictionary *v5; // x0
  void *v6; // x8
  objc_super v8; // [xsp+0h] [xbp-20h] BYREF

  v8.receiver = self;
  v8.super_class = (Class)&OBJC_CLASS___DLWTunnelControlChannel;
  v2 = -[DLWTunnelControlChannel init](&v8, "init");
  if ( v2 )
  {
    v3 = dispatch_queue_create("DLWTunnelControlChannel.queue", 0);
    v4 = (void *)*((_QWORD *)v2 + 1);
    *((_QWORD *)v2 + 1) = v3;
    objc_release(v4);
    dispatch_queue_set_specific(*((dispatch_queue_t *)v2 + 1), off_1007E8DE8, v2, 0);
    v5 = objc_retainAutoreleasedReturnValue(
           +[NSMutableDictionary dictionaryWithCapacity:](
             &OBJC_CLASS___NSMutableDictionary,
             "dictionaryWithCapacity:",
             4));
    v6 = (void *)*((_QWORD *)v2 + 4);
    *((_QWORD *)v2 + 4) = v5;
    objc_release(v6);
    objc_msgSend(v2, "updateAddress");
  }
  return (DLWTunnelControlChannel *)v2;
}