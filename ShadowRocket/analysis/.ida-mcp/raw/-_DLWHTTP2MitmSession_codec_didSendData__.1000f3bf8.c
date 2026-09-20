// -[DLWHTTP2MitmSession codec:didSendData:] @ 0x1000f3bf8 size=0x11c
void __cdecl -[DLWHTTP2MitmSession codec:didSendData:](DLWHTTP2MitmSession *self, SEL a2, id a3, id a4)
{
  id v5; // x19
  DLWHTTP2MitmSessionDelegate *v6; // x0
  DLWHTTP2MitmSessionDelegate *v7; // x21
  unsigned __int8 v8; // w22
  void *v9; // x21
  DLWHTTP2MitmSession *v10; // x20
  NSObject *v11; // x22
  id v12; // x21
  DLWHTTP2MitmSession *v13; // x20
  _QWORD v14[4]; // [xsp+0h] [xbp-50h] BYREF
  id v15; // [xsp+20h] [xbp-30h]
  id v16; // [xsp+28h] [xbp-28h]

  v5 = objc_retain(a4);
  if ( objc_msgSend(v5, "length") )
  {
    v6 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2MitmSession delegate](self, "delegate"));
    if ( v6 )
    {
      v7 = v6;
      v8 = -[DLWHTTP2MitmSession isClosed](self, "isClosed");
      objc_release(v7);
      if ( (v8 & 1) == 0 )
      {
        v9 = objc_msgSend(v5, "copy");
        v10 = objc_retain(self);
        v11 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2MitmSession queue](v10, "queue"));
        v14[0] = _NSConcreteStackBlock;
        v14[1] = 3254779904LL;
        v14[2] = sub_1000F3D14;
        v14[3] = &unk_1007186A0;
        v15 = v10;
        v16 = v9;
        v12 = objc_retain(v9);
        v13 = objc_retain(v10);
        dispatch_async(v11, v14);
        objc_release(v11);
        objc_release(v16);
        objc_release(v15);
        objc_release(v12);
        objc_release(v13);
      }
    }
  }
  objc_release(v5);
}