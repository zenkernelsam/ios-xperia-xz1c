// -[DLWUdpSocket connectToHost:port:toInterface:] @ 0x10001f118
// local variable allocation has failed, the output may be wrong!
void __cdecl -[DLWUdpSocket connectToHost:port:toInterface:](
        DLWUdpSocket *self,
        SEL a2,
        id a3,
        unsigned __int16 a4,
        unsigned int a5)
{
  __int64 v6; // x21
  id v8; // x19
  DLWSocketAddress *v9; // x20
  OS_dispatch_queue *v10; // x21
  void *v11; // x0
  DLWUdpSocket *v12; // x22
  NSObject *v13; // x23
  DLWUdpSocket *v14; // x21
  _QWORD v15[4]; // [xsp+8h] [xbp-98h] BYREF
  id v16; // [xsp+28h] [xbp-78h]
  id v17; // [xsp+30h] [xbp-70h]
  __int16 v18; // [xsp+38h] [xbp-68h]
  _QWORD block[5]; // [xsp+40h] [xbp-60h] BYREF
  DLWSocketAddress *v20; // [xsp+68h] [xbp-38h]

  v6 = a4;
  v8 = objc_retain(a3);
  -[DLWUdpSocket setHost:](self, "setHost:", v8);
  -[DLWUdpSocket setPort:](self, "setPort:", v6);
  self->interfaceIndex = a5;
  v9 = objc_retainAutoreleasedReturnValue(+[DLWSocketAddress addressWithHost:port:](&OBJC_CLASS___DLWSocketAddress, "addressWithHost:port:", v8, v6));
  if ( v9 )
  {
    v10 = objc_retainAutoreleasedReturnValue(-[DLWUdpSocket queue](self, "queue"));
    block[0] = _NSConcreteStackBlock;
    block[1] = 3254779904LL;
    block[2] = sub_10001F2B4;
    block[3] = &unk_1007186A0;
    block[4] = self;
    v20 = objc_retain(v9);
    dispatch_async((dispatch_queue_t)v10, block);
    objc_release(v10);
    v11 = v20;
  }
  else
  {
    v12 = objc_retain(self);
    v13 = objc_retainAutoreleasedReturnValue(dispatch_get_global_queue(0, 0));
    v15[0] = _NSConcreteStackBlock;
    v15[1] = 3254779904LL;
    v15[2] = sub_10001F2E4;
    v15[3] = &unk_100718E70;
    v18 = v6;
    v16 = objc_retain(v8);
    v17 = v12;
    v14 = objc_retain(v12);
    dispatch_async(v13, v15);
    objc_release(v13);
    objc_release(v17);
    objc_release(v16);
    v11 = v14;
  }
  objc_release(v11);
  objc_release(v9);
  objc_release(v8);
}
