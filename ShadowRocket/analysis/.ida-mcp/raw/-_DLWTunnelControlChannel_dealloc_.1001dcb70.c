// -[DLWTunnelControlChannel dealloc] @ 0x1001dcb70 size=0xb4
void __cdecl -[DLWTunnelControlChannel dealloc](DLWTunnelControlChannel *self, SEL a2)
{
  OS_dispatch_queue *v3; // x20
  objc_super v4; // [xsp+8h] [xbp-48h] BYREF
  _QWORD block[5]; // [xsp+18h] [xbp-38h] BYREF

  if ( dispatch_get_specific(off_1007E8DE8) == self )
  {
    -[DLWTunnelControlChannel stopOnQueue](self, "stopOnQueue");
  }
  else
  {
    v3 = objc_retainAutoreleasedReturnValue(-[DLWTunnelControlChannel queue](self, "queue"));
    block[0] = _NSConcreteStackBlock;
    block[1] = 3221225472LL;
    block[2] = sub_1001DCC24;
    block[3] = &unk_10071DF30;
    block[4] = self;
    dispatch_sync((dispatch_queue_t)v3, block);
    objc_release(v3);
  }
  v4.receiver = self;
  v4.super_class = (Class)&OBJC_CLASS___DLWTunnelControlChannel;
  -[DLWTunnelControlChannel dealloc](&v4, "dealloc");
}