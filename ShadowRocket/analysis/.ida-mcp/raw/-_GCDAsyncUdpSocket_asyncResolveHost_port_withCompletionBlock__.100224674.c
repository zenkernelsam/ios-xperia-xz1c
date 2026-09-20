// -[GCDAsyncUdpSocket asyncResolveHost:port:withCompletionBlock:] @ 0x100224674
void __cdecl -[GCDAsyncUdpSocket asyncResolveHost:port:withCompletionBlock:](
        GCDAsyncUdpSocket *self,
        SEL a2,
        id a3,
        unsigned __int16 a4,
        id a5)
{
  id v8; // x20
  void *v9; // x23
  NSObject *v10; // x19
  id v11; // x21
  id v12; // x20
  id v13; // x19
  NSObject *socketQueue; // x21
  _QWORD v15[4]; // [xsp+0h] [xbp-A0h] BYREF
  id v16; // [xsp+20h] [xbp-80h]
  GCDAsyncUdpSocket *v17; // [xsp+28h] [xbp-78h]
  id v18; // [xsp+30h] [xbp-70h]
  unsigned __int16 v19; // [xsp+38h] [xbp-68h]
  _QWORD block[4]; // [xsp+40h] [xbp-60h] BYREF
  id v21; // [xsp+60h] [xbp-40h]
  id v22; // [xsp+68h] [xbp-38h]

  v8 = objc_retain(a5);
  if ( a3 )
  {
    v9 = objc_msgSend(a3, "copy");
    v10 = objc_retainAutoreleasedReturnValue(dispatch_get_global_queue(0, 0));
    v15[0] = _NSConcreteStackBlock;
    v15[1] = 3254779904LL;
    v15[2] = sub_100224824;
    v15[3] = &unk_10071E508;
    v19 = a4;
    v16 = v9;
    v17 = self;
    v18 = v8;
    v11 = objc_retain(v8);
    v12 = objc_retain(v9);
    dispatch_async(v10, v15);
    objc_release(v18);
    objc_release(v16);
  }
  else
  {
    v13 = objc_retainAutoreleasedReturnValue(
            -[GCDAsyncUdpSocket badParamError:](
              self,
              "badParamError:",
              CFSTR("The host param is nil. Should be domain name or IP address string.")));
    socketQueue = (NSObject *)self->socketQueue;
    block[0] = _NSConcreteStackBlock;
    block[1] = 3254779904LL;
    block[2] = sub_1002247EC;
    block[3] = &unk_100718418;
    v21 = v13;
    v22 = v8;
    v12 = objc_retain(v8);
    v10 = (NSObject *)objc_retain(v13);
    dispatch_async(socketQueue, block);
    objc_release(v21);
    v11 = v22;
  }
  objc_release(v11);
  objc_release(v12);
  objc_release(v10);
}
