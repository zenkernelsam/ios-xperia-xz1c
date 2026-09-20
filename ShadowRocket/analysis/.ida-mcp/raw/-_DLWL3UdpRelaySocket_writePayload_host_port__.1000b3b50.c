// -[DLWL3UdpRelaySocket writePayload:host:port:] @ 0x1000b3b50 size=0xac
void __cdecl -[DLWL3UdpRelaySocket writePayload:host:port:](
        DLWL3UdpRelaySocket *self,
        SEL a2,
        id a3,
        id a4,
        unsigned __int16 a5)
{
  id v6; // x20
  OS_dispatch_queue *v7; // x21
  id v8; // x19
  _QWORD v9[5]; // [xsp+0h] [xbp-50h] BYREF
  id v10; // [xsp+28h] [xbp-28h]

  v6 = objc_retain(a3);
  v7 = objc_retainAutoreleasedReturnValue(-[DLWRelaySocket queue](self, "queue"));
  v9[0] = _NSConcreteStackBlock;
  v9[1] = 3254779904LL;
  v9[2] = sub_1000B3BFC;
  v9[3] = &unk_1007186A0;
  v9[4] = self;
  v10 = v6;
  v8 = objc_retain(v6);
  dispatch_async((dispatch_queue_t)v7, v9);
  objc_release(v7);
  objc_release(v10);
  objc_release(v8);
}