// -[GCDAsyncSocket setAutoDisconnectOnClosedReadStream:] @ 0x100221298
void __cdecl -[GCDAsyncSocket setAutoDisconnectOnClosedReadStream:](GCDAsyncSocket *self, SEL a2, bool a3)
{
  _QWORD *v4; // x20
  _QWORD v5[5]; // [xsp+0h] [xbp-40h] BYREF
  bool v6; // [xsp+28h] [xbp-18h]

  v5[0] = _NSConcreteStackBlock;
  v5[1] = 3254779904LL;
  v5[2] = sub_10022132C;
  v5[3] = &unk_1007183E8;
  v6 = a3;
  v5[4] = self;
  v4 = objc_retainBlock(v5);
  if ( dispatch_get_specific(self->IsOnSocketQueueOrTargetQueueKey) )
    ((void (__fastcall *)(_QWORD *))v4[2])(v4);
  else
    dispatch_async((dispatch_queue_t)self->socketQueue, v4);
  objc_release(v4);
}
