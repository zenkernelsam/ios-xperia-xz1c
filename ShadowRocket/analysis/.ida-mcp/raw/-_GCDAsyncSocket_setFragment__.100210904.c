// -[GCDAsyncSocket setFragment:] @ 0x100210904
void __cdecl -[GCDAsyncSocket setFragment:](GCDAsyncSocket *self, SEL a2, id a3)
{
  id v4; // x19
  _QWORD *v5; // x21
  _QWORD v6[4]; // [xsp+0h] [xbp-50h] BYREF
  id v7; // [xsp+20h] [xbp-30h]
  GCDAsyncSocket *v8; // [xsp+28h] [xbp-28h]

  v6[0] = _NSConcreteStackBlock;
  v6[1] = 3254779904LL;
  v6[2] = sub_1002109BC;
  v6[3] = &unk_1007186A0;
  v4 = objc_retain(objc_retain(a3));
  v7 = v4;
  v8 = self;
  v5 = objc_retainBlock(v6);
  if ( dispatch_get_specific(self->IsOnSocketQueueOrTargetQueueKey) )
    ((void (__fastcall *)(_QWORD *))v5[2])(v5);
  else
    dispatch_async((dispatch_queue_t)self->socketQueue, v5);
  objc_release(v5);
  objc_release(v7);
  objc_release(v4);
}
