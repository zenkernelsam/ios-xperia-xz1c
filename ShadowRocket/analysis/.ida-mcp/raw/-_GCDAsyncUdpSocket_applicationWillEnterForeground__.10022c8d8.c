// -[GCDAsyncUdpSocket applicationWillEnterForeground:] @ 0x10022c8d8
void __cdecl -[GCDAsyncUdpSocket applicationWillEnterForeground:](GCDAsyncUdpSocket *self, SEL a2, id a3)
{
  _QWORD *v4; // x20
  _QWORD v5[5]; // [xsp+8h] [xbp-38h] BYREF

  v5[0] = _NSConcreteStackBlock;
  v5[1] = 3254779904LL;
  v5[2] = sub_10022C968;
  v5[3] = &unk_100718448;
  v5[4] = self;
  v4 = objc_retainBlock(v5);
  if ( dispatch_get_specific(self->IsOnSocketQueueOrTargetQueueKey) )
    ((void (__fastcall *)(_QWORD *))v4[2])(v4);
  else
    dispatch_async((dispatch_queue_t)self->socketQueue, v4);
  objc_release(v4);
}
