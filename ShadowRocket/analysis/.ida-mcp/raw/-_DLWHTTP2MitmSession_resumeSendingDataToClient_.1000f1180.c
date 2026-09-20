// -[DLWHTTP2MitmSession resumeSendingDataToClient] @ 0x1000f1180 size=0x2f0
void __cdecl -[DLWHTTP2MitmSession resumeSendingDataToClient](DLWHTTP2MitmSession *self, SEL a2)
{
  NSMutableData *v3; // x20
  NSUInteger v4; // x21
  NSMutableData *v5; // x20
  unsigned __int64 v6; // x21
  NSMutableData *v7; // x22
  NSData *v8; // x20
  NSMutableData *v9; // x22
  void *v10; // x23
  NSMutableData *v11; // x21
  NSMutableData *v12; // x23
  char *v13; // x24
  NSMutableData *v14; // x25
  NSMutableData *v15; // x22
  DLWHTTP2MitmSessionDelegate *v16; // x0
  DLWHTTP2MitmSessionDelegate *v17; // x21
  NSMutableData *v18; // x22
  NSMutableData *v19; // x22
  unsigned int v20; // w23
  _QWORD block[5]; // [xsp+8h] [xbp-68h] BYREF

  if ( !-[DLWHTTP2MitmSession isClosed](self, "isClosed") )
  {
    v3 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2MitmSession pendingClientData](self, "pendingClientData"));
    v4 = -[NSMutableData length](v3, "length");
    objc_release(v3);
    if ( v4 )
    {
      if ( -[DLWHTTP2MitmSession canSendDataToClientNow](self, "canSendDataToClientNow") )
      {
        v5 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2MitmSession pendingClientData](self, "pendingClientData"));
        v6 = -[NSMutableData length](v5, "length");
        objc_release(v5);
        if ( v6 >= 0x4000 )
          v6 = 0x4000;
        v7 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2MitmSession pendingClientData](self, "pendingClientData"));
        v8 = objc_retainAutoreleasedReturnValue(
               +[NSData dataWithBytes:length:](
                 &OBJC_CLASS___NSData,
                 "dataWithBytes:length:",
                 -[NSMutableData bytes](objc_retainAutorelease(v7), "bytes"),
                 v6));
        objc_release(v7);
        v9 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2MitmSession pendingClientData](self, "pendingClientData"));
        v10 = -[NSMutableData length](v9, "length");
        objc_release(v9);
        if ( (void *)v6 == v10 )
        {
          v11 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2MitmSession pendingClientData](self, "pendingClientData"));
          -[NSMutableData setLength:](v11, "setLength:", 0);
        }
        else
        {
          v12 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2MitmSession pendingClientData](self, "pendingClientData"));
          v13 = (char *)-[NSMutableData bytes](objc_retainAutorelease(v12), "bytes");
          v14 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2MitmSession pendingClientData](self, "pendingClientData"));
          v11 = objc_retainAutoreleasedReturnValue(
                  +[NSData dataWithBytes:length:](
                    &OBJC_CLASS___NSData,
                    "dataWithBytes:length:",
                    &v13[v6],
                    (char *)-[NSMutableData length](v14, "length") - v6));
          objc_release(v14);
          objc_release(v12);
          v15 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2MitmSession pendingClientData](self, "pendingClientData"));
          -[NSMutableData setData:](v15, "setData:", v11);
          objc_release(v15);
        }
        objc_release(v11);
        v16 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2MitmSession delegate](self, "delegate"));
        v17 = v16;
        if ( v16 )
          -[DLWHTTP2MitmSessionDelegate mitmSession:didSendDataToClient:](
            v16,
            "mitmSession:didSendDataToClient:",
            self,
            v8);
        v18 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2MitmSession pendingClientData](self, "pendingClientData"));
        -[DLWHTTP2MitmSession setClientWriteBlocked:](
          self,
          "setClientWriteBlocked:",
          -[NSMutableData length](v18, "length") != 0);
        objc_release(v18);
        -[DLWHTTP2MitmSession updateUpstreamReadControl](self, "updateUpstreamReadControl");
        v19 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2MitmSession pendingClientData](self, "pendingClientData"));
        if ( -[NSMutableData length](v19, "length") )
        {
          v20 = -[DLWHTTP2MitmSession canSendDataToClientNow](self, "canSendDataToClientNow");
          objc_release(v19);
          if ( !v20 )
          {
LABEL_17:
            objc_release(v17);
            objc_release(v8);
            return;
          }
          v19 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2MitmSession queue](self, "queue"));
          block[0] = _NSConcreteStackBlock;
          block[1] = 3254779904LL;
          block[2] = sub_1000F1470;
          block[3] = &unk_100718448;
          block[4] = self;
          dispatch_async(&v19->super.super, block);
        }
        objc_release(v19);
        goto LABEL_17;
      }
    }
    else
    {
      -[DLWHTTP2MitmSession setClientWriteBlocked:](self, "setClientWriteBlocked:", 0);
    }
    -[DLWHTTP2MitmSession updateUpstreamReadControl](self, "updateUpstreamReadControl");
  }
}