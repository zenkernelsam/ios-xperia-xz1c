// -[DLWTcpTunnel inputPacket:] @ 0x1000ba3dc size=0xac
void __cdecl -[DLWTcpTunnel inputPacket:](DLWTcpTunnel *self, SEL a2, id a3)
{
  id v4; // x20
  OS_dispatch_queue *v5; // x21
  id v6; // x19
  _QWORD v7[5]; // [xsp+0h] [xbp-50h] BYREF
  id v8; // [xsp+28h] [xbp-28h]

  v4 = objc_retain(a3);
  v5 = objc_retainAutoreleasedReturnValue(-[DLWTcpTunnel queue](self, "queue"));
  v7[0] = _NSConcreteStackBlock;
  v7[1] = 3254779904LL;
  v7[2] = sub_1000BA488;
  v7[3] = &unk_1007186A0;
  v7[4] = self;
  v8 = v4;
  v6 = objc_retain(v4);
  dispatch_async((dispatch_queue_t)v5, v7);
  objc_release(v5);
  objc_release(v8);
  objc_release(v6);
}