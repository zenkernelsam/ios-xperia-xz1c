// -[GCDAsyncUdpSocket setMaxReceiveIPv6BufferSize:] @ 0x100223720
void __cdecl -[GCDAsyncUdpSocket setMaxReceiveIPv6BufferSize:](GCDAsyncUdpSocket *self, SEL a2, unsigned int a3)
{
  _QWORD *v4; // x20
  _QWORD v5[5]; // [xsp+0h] [xbp-40h] BYREF
  unsigned int v6; // [xsp+28h] [xbp-18h]

  v5[0] = _NSConcreteStackBlock;
  v5[1] = 3254779904LL;
  v5[2] = sub_1002237B4;
  v5[3] = &unk_100719848;
  v5[4] = self;
  v6 = a3;
  v4 = objc_retainBlock(v5);
  if ( dispatch_get_specific(self->IsOnSocketQueueOrTargetQueueKey) )
    ((void (__fastcall *)(_QWORD *))v4[2])(v4);
  else
    dispatch_async((dispatch_queue_t)self->socketQueue, v4);
  objc_release(v4);
}
