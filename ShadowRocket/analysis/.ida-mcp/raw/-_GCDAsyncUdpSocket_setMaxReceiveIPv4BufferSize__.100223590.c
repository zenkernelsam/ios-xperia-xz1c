// -[GCDAsyncUdpSocket setMaxReceiveIPv4BufferSize:] @ 0x100223590
void __cdecl -[GCDAsyncUdpSocket setMaxReceiveIPv4BufferSize:](GCDAsyncUdpSocket *self, SEL a2, unsigned __int16 a3)
{
  _QWORD *v4; // x20
  _QWORD v5[5]; // [xsp+0h] [xbp-40h] BYREF
  unsigned __int16 v6; // [xsp+28h] [xbp-18h]

  v5[0] = _NSConcreteStackBlock;
  v5[1] = 3254779904LL;
  v5[2] = sub_100223624;
  v5[3] = &unk_10071E4A8;
  v5[4] = self;
  v6 = a3;
  v4 = objc_retainBlock(v5);
  if ( dispatch_get_specific(self->IsOnSocketQueueOrTargetQueueKey) )
    ((void (__fastcall *)(_QWORD *))v4[2])(v4);
  else
    dispatch_async((dispatch_queue_t)self->socketQueue, v4);
  objc_release(v4);
}
