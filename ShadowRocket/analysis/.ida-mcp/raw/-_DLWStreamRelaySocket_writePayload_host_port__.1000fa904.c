// -[DLWStreamRelaySocket writePayload:host:port:] @ 0x1000fa904
void __cdecl -[DLWStreamRelaySocket writePayload:host:port:](
        DLWStreamRelaySocket *self,
        SEL a2,
        id a3,
        id a4,
        unsigned __int16 a5)
{
  id v6; // x19
  OS_dispatch_queue *v7; // x21
  _QWORD v8[5]; // [xsp+0h] [xbp-50h] BYREF
  id v9; // [xsp+28h] [xbp-28h]

  v6 = objc_retain(a3);
  if ( objc_msgSend(v6, "length") )
  {
    v7 = objc_retainAutoreleasedReturnValue(-[DLWRelaySocket queue](self, "queue"));
    v8[0] = _NSConcreteStackBlock;
    v8[1] = 3254779904LL;
    v8[2] = sub_1000FA9B8;
    v8[3] = &unk_1007186A0;
    v8[4] = self;
    v9 = objc_retain(v6);
    dispatch_async((dispatch_queue_t)v7, v8);
    objc_release(v7);
    objc_release(v9);
  }
  objc_release(v6);
}
