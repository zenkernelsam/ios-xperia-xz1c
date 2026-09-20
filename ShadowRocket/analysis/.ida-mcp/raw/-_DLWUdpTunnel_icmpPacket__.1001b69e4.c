// -[DLWUdpTunnel icmpPacket:] @ 0x1001b69e4 size=0xac
void __cdecl -[DLWUdpTunnel icmpPacket:](DLWUdpTunnel *self, SEL a2, id a3)
{
  id v4; // x20
  OS_dispatch_queue *v5; // x21
  id v6; // x19
  _QWORD v7[4]; // [xsp+0h] [xbp-50h] BYREF
  id v8; // [xsp+20h] [xbp-30h]
  DLWUdpTunnel *v9; // [xsp+28h] [xbp-28h]

  v4 = objc_retain(a3);
  v5 = objc_retainAutoreleasedReturnValue(-[DLWUdpTunnel queue](self, "queue"));
  v7[0] = _NSConcreteStackBlock;
  v7[1] = 3254779904LL;
  v7[2] = sub_1001B6A90;
  v7[3] = &unk_1007186A0;
  v8 = v4;
  v9 = self;
  v6 = objc_retain(v4);
  dispatch_async((dispatch_queue_t)v5, v7);
  objc_release(v5);
  objc_release(v8);
  objc_release(v6);
}