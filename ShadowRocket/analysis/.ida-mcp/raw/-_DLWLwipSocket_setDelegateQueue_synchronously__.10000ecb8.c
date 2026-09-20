// -[DLWLwipSocket setDelegateQueue:synchronously:] @ 0x10000ecb8
void __cdecl -[DLWLwipSocket setDelegateQueue:synchronously:](DLWLwipSocket *self, SEL a2, id a3, bool a4)
{
  _BOOL4 v4; // w20
  id v6; // x19
  _QWORD *v7; // x22
  __int64 v8; // x1
  NSObject *socketQueue; // x0
  _QWORD v10[5]; // [xsp+0h] [xbp-50h] BYREF
  id v11; // [xsp+28h] [xbp-28h]

  v4 = a4;
  v10[0] = _NSConcreteStackBlock;
  v10[1] = 3254779904LL;
  v10[2] = sub_10000ED80;
  v10[3] = &unk_1007186A0;
  v10[4] = self;
  v6 = objc_retain(objc_retain(a3));
  v11 = v6;
  v7 = objc_retainBlock(v10);
  if ( (unsigned int)sub_1000B8268(v7, v8) )
  {
    ((void (__fastcall *)(_QWORD *))v7[2])(v7);
  }
  else
  {
    socketQueue = (NSObject *)self->socketQueue;
    if ( v4 )
      dispatch_sync(socketQueue, v7);
    else
      dispatch_async(socketQueue, v7);
  }
  objc_release(v7);
  objc_release(v11);
  objc_release(v6);
}
