// -[DLWMuxSocket muxConnectionDidWriteData:] @ 0x100051118
void __cdecl -[DLWMuxSocket muxConnectionDidWriteData:](DLWMuxSocket *self, SEL a2, id a3)
{
  _QWORD *v4; // x20
  __int64 v5; // x1
  _QWORD v6[5]; // [xsp+8h] [xbp-38h] BYREF

  v6[0] = _NSConcreteStackBlock;
  v6[1] = 3254779904LL;
  v6[2] = sub_1000511A4;
  v6[3] = &unk_100718448;
  v6[4] = self;
  v4 = objc_retainBlock(v6);
  if ( (unsigned int)sub_10000A884(v4, v5) )
    ((void (__fastcall *)(_QWORD *))v4[2])(v4);
  else
    dispatch_async((dispatch_queue_t)self->socketQueue, v4);
  objc_release(v4);
}
