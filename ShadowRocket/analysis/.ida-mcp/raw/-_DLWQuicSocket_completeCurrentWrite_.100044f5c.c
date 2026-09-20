// -[DLWQuicSocket completeCurrentWrite] @ 0x100044f5c
void __cdecl -[DLWQuicSocket completeCurrentWrite](DLWQuicSocket *self, SEL a2)
{
  id WeakRetained; // x0
  void *v4; // x20
  signed __int64 tag; // x22
  NSObject *delegateQueue; // x21
  _QWORD block[4]; // [xsp+8h] [xbp-58h] BYREF
  id v8; // [xsp+28h] [xbp-38h]
  DLWQuicSocket *v9; // [xsp+30h] [xbp-30h]
  signed __int64 v10; // [xsp+38h] [xbp-28h]

  WeakRetained = objc_loadWeakRetained((id *)&self->delegate);
  v4 = WeakRetained;
  if ( self->delegateQueue && (objc_opt_respondsToSelector(WeakRetained, "quicSocket:didWriteDataWithTag:") & 1) != 0 )
  {
    tag = self->currentWrite->tag;
    delegateQueue = (NSObject *)self->delegateQueue;
    block[0] = _NSConcreteStackBlock;
    block[1] = 3254779904LL;
    block[2] = sub_100045028;
    block[3] = &unk_100718920;
    v8 = objc_retain(v4);
    v9 = self;
    v10 = tag;
    dispatch_async(delegateQueue, block);
    objc_release(v8);
  }
  -[DLWQuicSocket endCurrentWrite](self, "endCurrentWrite");
  objc_release(v4);
}
