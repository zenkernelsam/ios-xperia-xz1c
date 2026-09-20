// -[DLWTailscaleTunnel inputPacket:] @ 0x10013d470 size=0xc0
void __cdecl -[DLWTailscaleTunnel inputPacket:](DLWTailscaleTunnel *self, SEL a2, id a3)
{
  id v4; // x19
  unsigned __int8 v5; // w8
  OS_dispatch_queue *v6; // x21
  _QWORD v7[5]; // [xsp+0h] [xbp-50h] BYREF
  id v8; // [xsp+28h] [xbp-28h]

  v4 = objc_retain(a3);
  if ( objc_msgSend(v4, "length") )
  {
    v5 = atomic_load((unsigned __int8 *)&self->_routeAvailable);
    if ( (v5 & 1) != 0 )
    {
      v6 = objc_retainAutoreleasedReturnValue(-[DLWTailscaleTunnel queue](self, "queue"));
      v7[0] = _NSConcreteStackBlock;
      v7[1] = 3254779904LL;
      v7[2] = sub_10013D530;
      v7[3] = &unk_1007186A0;
      v7[4] = self;
      v8 = objc_retain(v4);
      dispatch_async((dispatch_queue_t)v6, v7);
      objc_release(v6);
      objc_release(v8);
    }
  }
  objc_release(v4);
}