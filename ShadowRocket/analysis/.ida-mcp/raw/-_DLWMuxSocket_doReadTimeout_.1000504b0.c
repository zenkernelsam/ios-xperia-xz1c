// -[DLWMuxSocket doReadTimeout] @ 0x1000504b0
void __cdecl -[DLWMuxSocket doReadTimeout](DLWMuxSocket *self, SEL a2)
{
  id WeakRetained; // x19
  GCDAsyncReadPacket *v4; // x21
  NSObject *delegateQueue; // x22
  GCDAsyncReadPacket *v6; // x20
  _QWORD block[4]; // [xsp+8h] [xbp-58h] BYREF
  id v8; // [xsp+28h] [xbp-38h]
  DLWMuxSocket *v9; // [xsp+30h] [xbp-30h]
  id v10; // [xsp+38h] [xbp-28h]

  self->flags |= 8u;
  WeakRetained = objc_loadWeakRetained((id *)&self->delegate);
  if ( self->delegateQueue && (*(_BYTE *)&self->delegateFlags & 0x20) != 0 )
  {
    v4 = objc_retain(self->currentRead);
    delegateQueue = (NSObject *)self->delegateQueue;
    block[0] = _NSConcreteStackBlock;
    block[1] = 3254779904LL;
    block[2] = sub_100050598;
    block[3] = &unk_100718890;
    v8 = objc_retain(WeakRetained);
    v9 = self;
    v10 = v4;
    v6 = objc_retain(v4);
    dispatch_async(delegateQueue, block);
    objc_release(v10);
    objc_release(v8);
    objc_release(v6);
  }
  else
  {
    -[DLWMuxSocket doReadTimeoutWithExtension:](self, "doReadTimeoutWithExtension:", 0.0);
  }
  objc_release(WeakRetained);
}
