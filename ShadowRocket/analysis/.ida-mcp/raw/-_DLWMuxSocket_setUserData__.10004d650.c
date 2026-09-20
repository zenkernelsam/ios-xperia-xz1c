// -[DLWMuxSocket setUserData:] @ 0x10004d650
void __cdecl -[DLWMuxSocket setUserData:](DLWMuxSocket *self, SEL a2, id a3)
{
  id v4; // x19
  _QWORD *v5; // x21
  __int64 v6; // x1
  _QWORD v7[5]; // [xsp+0h] [xbp-50h] BYREF
  id v8; // [xsp+28h] [xbp-28h]

  v7[0] = _NSConcreteStackBlock;
  v7[1] = 3254779904LL;
  v7[2] = sub_10004D708;
  v7[3] = &unk_1007186A0;
  v7[4] = self;
  v4 = objc_retain(objc_retain(a3));
  v8 = v4;
  v5 = objc_retainBlock(v7);
  if ( (unsigned int)sub_10000A884(v5, v6) )
    ((void (__fastcall *)(_QWORD *))v5[2])(v5);
  else
    dispatch_async((dispatch_queue_t)self->socketQueue, v5);
  objc_release(v5);
  objc_release(v8);
  objc_release(v4);
}
