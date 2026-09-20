// -[GCDAsyncUdpSocket setIPVersionNeutral] @ 0x1002233f0
void __cdecl -[GCDAsyncUdpSocket setIPVersionNeutral](GCDAsyncUdpSocket *self, SEL a2)
{
  _QWORD *v3; // x20
  _QWORD v4[5]; // [xsp+8h] [xbp-38h] BYREF

  v4[0] = _NSConcreteStackBlock;
  v4[1] = 3254779904LL;
  v4[2] = sub_100223480;
  v4[3] = &unk_100718448;
  v4[4] = self;
  v3 = objc_retainBlock(v4);
  if ( dispatch_get_specific(self->IsOnSocketQueueOrTargetQueueKey) )
    ((void (__fastcall *)(_QWORD *))v3[2])(v3);
  else
    dispatch_async((dispatch_queue_t)self->socketQueue, v3);
  objc_release(v3);
}
