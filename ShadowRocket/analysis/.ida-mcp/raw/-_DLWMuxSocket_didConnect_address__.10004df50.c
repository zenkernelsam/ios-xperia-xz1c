// -[DLWMuxSocket didConnect:address:] @ 0x10004df50
void __cdecl -[DLWMuxSocket didConnect:address:](DLWMuxSocket *self, SEL a2, int a3, id a4)
{
  __int64 v4; // x29
  __int64 v5; // x30
  id v7; // x20
  id v8; // x20
  id WeakRetained; // x0
  void *v10; // x21
  NSObject *delegateQueue; // x22
  void **v12; // [xsp+0h] [xbp-80h] BYREF
  __int64 v13; // [xsp+8h] [xbp-78h]
  __int64 (__fastcall *v14)(); // [xsp+10h] [xbp-70h]
  void *v15; // [xsp+18h] [xbp-68h]
  id v16; // [xsp+20h] [xbp-60h]
  DLWMuxSocket *v17; // [xsp+28h] [xbp-58h]
  id v18; // [xsp+30h] [xbp-50h]
  __int16 v19; // [xsp+38h] [xbp-48h]
  id v20; // [xsp+40h] [xbp-40h] BYREF
  __int16 v21; // [xsp+4Eh] [xbp-32h] BYREF
  __int64 v22; // [xsp+70h] [xbp-10h]
  __int64 v23; // [xsp+78h] [xbp-8h]

  if ( self->stateIndex == a3 )
  {
    v22 = v4;
    v23 = v5;
    self->flags |= 2u;
    v7 = objc_retain(a4);
    -[DLWMuxSocket endConnectTimeout](self, "endConnectTimeout");
    v20 = 0;
    +[GCDAsyncSocket getHost:port:fromAddress:](
      &OBJC_CLASS___GCDAsyncSocket,
      "getHost:port:fromAddress:",
      &v20,
      &v21,
      v7);
    objc_release(v7);
    v8 = objc_retain(v20);
    WeakRetained = objc_loadWeakRetained((id *)&self->delegate);
    v10 = WeakRetained;
    delegateQueue = (NSObject *)self->delegateQueue;
    if ( delegateQueue )
    {
      if ( (*(_BYTE *)&self->delegateFlags & 1) != 0 )
      {
        v12 = _NSConcreteStackBlock;
        v13 = 3254779904LL;
        v14 = sub_10004E07C;
        v15 = &unk_100718AF0;
        v16 = objc_retain(WeakRetained);
        v17 = self;
        v18 = objc_retain(v8);
        v19 = v21;
        dispatch_async(delegateQueue, &v12);
        objc_release(v18);
        objc_release(v16);
      }
    }
    -[DLWMuxSocket maybeDequeueRead](self, "maybeDequeueRead", v12, v13, v14, v15);
    -[DLWMuxSocket maybeDequeueWrite](self, "maybeDequeueWrite");
    objc_release(v10);
    objc_release(v8);
  }
}
