// -[DLWMuxSocket setDatagram:] @ 0x10004d498
void __cdecl -[DLWMuxSocket setDatagram:](DLWMuxSocket *self, SEL a2, bool a3)
{
  _QWORD *v4; // x20
  __int64 v5; // x1
  _QWORD v6[5]; // [xsp+0h] [xbp-40h] BYREF
  bool v7; // [xsp+28h] [xbp-18h]

  v6[0] = _NSConcreteStackBlock;
  v6[1] = 3254779904LL;
  v6[2] = sub_10004D528;
  v6[3] = &unk_1007183E8;
  v7 = a3;
  v6[4] = self;
  v4 = objc_retainBlock(v6);
  if ( (unsigned int)sub_10000A884(v4, v5) )
    ((void (__fastcall *)(_QWORD *))v4[2])(v4);
  else
    dispatch_async((dispatch_queue_t)self->socketQueue, v4);
  objc_release(v4);
}
