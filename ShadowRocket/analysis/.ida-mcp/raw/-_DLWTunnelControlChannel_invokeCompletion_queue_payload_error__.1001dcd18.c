// -[DLWTunnelControlChannel invokeCompletion:queue:payload:error:] @ 0x1001dcd18 size=0x118
void __cdecl -[DLWTunnelControlChannel invokeCompletion:queue:payload:error:](
        DLWTunnelControlChannel *self,
        SEL a2,
        id a3,
        id a4,
        id a5,
        id a6)
{
  id v9; // x19
  NSObject *v10; // x20
  id v11; // x21
  id v12; // x22
  _QWORD block[4]; // [xsp+8h] [xbp-58h] BYREF
  id v14; // [xsp+28h] [xbp-38h]
  id v15; // [xsp+30h] [xbp-30h]
  id v16; // [xsp+38h] [xbp-28h]

  v9 = objc_retain(a3);
  v10 = (NSObject *)objc_retain(a4);
  v11 = objc_retain(a5);
  v12 = objc_retain(a6);
  if ( v9 )
  {
    if ( v10 )
    {
      block[0] = _NSConcreteStackBlock;
      block[1] = 3254779904LL;
      block[2] = sub_1001DCE30;
      block[3] = &unk_10071AEA0;
      v16 = objc_retain(v9);
      v14 = objc_retain(v11);
      v15 = objc_retain(v12);
      dispatch_async(v10, block);
      objc_release(v15);
      objc_release(v14);
      objc_release(v16);
    }
    else
    {
      (*((void (__fastcall **)(id, id, id))v9 + 2))(v9, v11, v12);
    }
  }
  objc_release(v12);
  objc_release(v11);
  objc_release(v10);
  objc_release(v9);
}