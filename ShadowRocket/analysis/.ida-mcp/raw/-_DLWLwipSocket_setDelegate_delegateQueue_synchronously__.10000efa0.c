// -[DLWLwipSocket setDelegate:delegateQueue:synchronously:] @ 0x10000efa0
void __cdecl -[DLWLwipSocket setDelegate:delegateQueue:synchronously:](
        DLWLwipSocket *self,
        SEL a2,
        id a3,
        id a4,
        bool a5)
{
  _BOOL4 v5; // w21
  id v8; // x20
  id v9; // x23
  id v10; // x19
  id v11; // x20
  _QWORD *v12; // x23
  __int64 v13; // x1
  NSObject *socketQueue; // x0
  _QWORD v15[5]; // [xsp+8h] [xbp-68h] BYREF
  id v16; // [xsp+30h] [xbp-40h]
  id v17; // [xsp+38h] [xbp-38h]

  v5 = a5;
  v8 = objc_retain(a3);
  v9 = objc_retain(a4);
  v15[0] = _NSConcreteStackBlock;
  v15[1] = 3254779904LL;
  v15[2] = sub_10000F0A8;
  v15[3] = &unk_100718890;
  v15[4] = self;
  v10 = objc_retain(v8);
  v16 = v10;
  v11 = objc_retain(v9);
  v17 = v11;
  v12 = objc_retainBlock(v15);
  if ( (unsigned int)sub_1000B8268(v12, v13) )
  {
    ((void (__fastcall *)(_QWORD *))v12[2])(v12);
  }
  else
  {
    socketQueue = (NSObject *)self->socketQueue;
    if ( v5 )
      dispatch_sync(socketQueue, v12);
    else
      dispatch_async(socketQueue, v12);
  }
  objc_release(v12);
  objc_release(v17);
  objc_release(v16);
  objc_release(v11);
  objc_release(v10);
}
