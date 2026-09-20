// -[GCDAsyncSocket setAlternateAddressDelay:] @ 0x100210678
void __cdecl -[GCDAsyncSocket setAlternateAddressDelay:](GCDAsyncSocket *self, SEL a2, double a3)
{
  _QWORD *v4; // x20
  _QWORD v5[6]; // [xsp+0h] [xbp-40h] BYREF

  v5[0] = _NSConcreteStackBlock;
  v5[1] = 3254779904LL;
  v5[2] = sub_10021070C;
  v5[3] = &unk_100718800;
  v5[4] = self;
  *(double *)&v5[5] = a3;
  v4 = objc_retainBlock(v5);
  if ( dispatch_get_specific(self->IsOnSocketQueueOrTargetQueueKey) )
    ((void (__fastcall *)(_QWORD *))v4[2])(v4);
  else
    dispatch_async((dispatch_queue_t)self->socketQueue, v4);
  objc_release(v4);
}
