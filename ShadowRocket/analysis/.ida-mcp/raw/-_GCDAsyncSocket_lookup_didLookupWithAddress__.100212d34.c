// -[GCDAsyncSocket lookup:didLookupWithAddress:] @ 0x100212d34
// local variable allocation has failed, the output may be wrong!
void __cdecl -[GCDAsyncSocket lookup:didLookupWithAddress:](GCDAsyncSocket *self, SEL a2, int a3, id a4)
{
  __int64 v4; // x20
  id v6; // x0
  void *v7; // x19
  void *v8; // x22
  id v9; // x0
  bool v10; // zf
  id v11; // x22
  void *v12; // x23
  void *v13; // x0
  id v14; // x0
  NSObject *socketQueue; // x22
  id v16; // x20
  _QWORD block[5]; // [xsp+8h] [xbp-68h] BYREF
  id v18; // [xsp+30h] [xbp-40h]
  int v19; // [xsp+38h] [xbp-38h]

  v4 = *(_QWORD *)&a3;
  v6 = objc_retain(a4);
  v7 = v6;
  if ( v6 )
  {
    v8 = objc_msgSend(v6, "length");
    v9 = objc_retain(v7);
    v10 = v8 == (void *)28;
    if ( v8 == (void *)28 )
      v11 = 0;
    else
      v11 = v9;
    if ( v10 )
      v12 = v9;
    else
      v12 = 0;
    -[GCDAsyncSocket lookup:didSucceedWithAddress4:address6:](
      self,
      "lookup:didSucceedWithAddress4:address6:",
      v4,
      v11,
      v12);
    objc_release(v12);
    v13 = v11;
  }
  else
  {
    v14 = objc_retainAutoreleasedReturnValue(-[GCDAsyncSocket otherError:](self, "otherError:", CFSTR("lookupErr")));
    socketQueue = (NSObject *)self->socketQueue;
    block[0] = _NSConcreteStackBlock;
    block[1] = 3254779904LL;
    block[2] = sub_100212E3C;
    block[3] = &unk_100718860;
    v19 = v4;
    block[4] = self;
    v18 = v14;
    v16 = objc_retain(v14);
    dispatch_async(socketQueue, block);
    objc_release(v18);
    v13 = v16;
  }
  objc_release(v13);
  objc_release(v7);
}
