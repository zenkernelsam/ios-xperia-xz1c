// -[DLWMuxSocket completeCurrentWrite] @ 0x100050a3c
void __cdecl -[DLWMuxSocket completeCurrentWrite](DLWMuxSocket *self, SEL a2)
{
  id WeakRetained; // x0
  void *v4; // x20
  NSObject *delegateQueue; // x21
  signed __int64 tag; // x22
  _QWORD block[4]; // [xsp+8h] [xbp-58h] BYREF
  id v8; // [xsp+28h] [xbp-38h]
  DLWMuxSocket *v9; // [xsp+30h] [xbp-30h]
  signed __int64 v10; // [xsp+38h] [xbp-28h]

  WeakRetained = objc_loadWeakRetained((id *)&self->delegate);
  v4 = WeakRetained;
  delegateQueue = (NSObject *)self->delegateQueue;
  if ( delegateQueue && (*(_BYTE *)&self->delegateFlags & 8) != 0 )
  {
    tag = self->currentWrite->tag;
    block[0] = _NSConcreteStackBlock;
    block[1] = 3254779904LL;
    block[2] = sub_100050AF8;
    block[3] = &unk_100718920;
    v8 = objc_retain(WeakRetained);
    v9 = self;
    v10 = tag;
    dispatch_async(delegateQueue, block);
    objc_release(v8);
  }
  -[DLWMuxSocket endCurrentWrite](self, "endCurrentWrite");
  objc_release(v4);
}
