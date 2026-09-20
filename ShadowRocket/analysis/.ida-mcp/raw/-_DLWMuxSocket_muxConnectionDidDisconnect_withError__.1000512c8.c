// -[DLWMuxSocket muxConnectionDidDisconnect:withError:] @ 0x1000512c8
void __cdecl -[DLWMuxSocket muxConnectionDidDisconnect:withError:](DLWMuxSocket *self, SEL a2, id a3, id a4)
{
  id v5; // x19
  _QWORD *v6; // x21
  __int64 v7; // x1
  _QWORD v8[5]; // [xsp+0h] [xbp-50h] BYREF
  id v9; // [xsp+28h] [xbp-28h]

  v8[0] = _NSConcreteStackBlock;
  v8[1] = 3254779904LL;
  v8[2] = sub_100051380;
  v8[3] = &unk_1007186A0;
  v8[4] = self;
  v5 = objc_retain(objc_retain(a4));
  v9 = v5;
  v6 = objc_retainBlock(v8);
  if ( (unsigned int)sub_10000A884(v6, v7) )
    ((void (__fastcall *)(_QWORD *))v6[2])(v6);
  else
    dispatch_async((dispatch_queue_t)self->socketQueue, v6);
  objc_release(v6);
  objc_release(v9);
  objc_release(v5);
}
