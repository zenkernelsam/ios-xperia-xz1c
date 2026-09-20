// -[DLWTcpSocket observeValueForKeyPath:ofObject:change:context:] @ 0x10015f1a0
void __cdecl -[DLWTcpSocket observeValueForKeyPath:ofObject:change:context:](
        DLWTcpSocket *self,
        SEL a2,
        id a3,
        id a4,
        id a5,
        void *a6)
{
  NWTCPConnection *v7; // x21
  __int64 v8; // x20
  DLWTcpSocket *v9; // x0
  __int64 v10; // x2
  const __CFString *v11; // x2
  DLWTcpSocketDelegate *v12; // x0
  DLWTcpSocketDelegate *v13; // x20
  NWTCPConnection *v14; // x21
  NWEndpoint *v15; // x22
  OS_dispatch_queue *v16; // x21
  NWEndpoint *v17; // x19
  NWTCPConnection *v18; // x20
  NSError *v19; // x21
  NWTCPConnection *v20; // x20
  NSError *v21; // x21
  _QWORD block[4]; // [xsp+8h] [xbp-58h] BYREF
  id v23; // [xsp+28h] [xbp-38h]
  DLWTcpSocket *v24; // [xsp+30h] [xbp-30h]
  id v25; // [xsp+38h] [xbp-28h]

  if ( off_1007E8490 != a6 )
    return;
  v7 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket tun](self, "tun", a3, a4, a5));
  v8 = -[NWTCPConnection state](v7, "state");
  objc_release(v7);
  if ( v8 <= 2 )
  {
    if ( v8 )
    {
      if ( v8 == 1 )
      {
        v9 = self;
        v10 = 2;
      }
      else
      {
        if ( v8 != 2 )
          return;
        v9 = self;
        v10 = 1;
      }
      -[DLWTcpSocket setState:](v9, "setState:", v10);
      return;
    }
    -[DLWTcpSocket setState:](self, "setState:", 0);
    v11 = CFSTR("NWTCPConnectionStateInvalid");
    goto LABEL_23;
  }
  if ( v8 != 3 )
  {
    if ( v8 == 4 )
    {
      -[DLWTcpSocket setState:](self, "setState:", 4);
      v18 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket tun](self, "tun"));
      v19 = objc_retainAutoreleasedReturnValue(-[NWTCPConnection error](v18, "error"));
      objc_release(v19);
      objc_release(v18);
      if ( v19 )
      {
        v20 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket tun](self, "tun"));
        v21 = objc_retainAutoreleasedReturnValue(-[NWTCPConnection error](v20, "error"));
        -[DLWTcpSocket tun_closeWithError:](self, "tun_closeWithError:", v21);
        objc_release(v21);
        objc_release(v20);
      }
      else
      {
        -[DLWTcpSocket tun_closeWithReason:](self, "tun_closeWithReason:", CFSTR("NWTCPConnectionStateDisconnected"));
      }
    }
    else if ( v8 != 5 )
    {
      return;
    }
    -[DLWTcpSocket setState:](self, "setState:", 5);
    v11 = CFSTR("NWTCPConnectionStateCancelled");
LABEL_23:
    -[DLWTcpSocket tun_closeWithReason:](self, "tun_closeWithReason:", v11);
    return;
  }
  -[DLWTcpSocket setState:](self, "setState:", 3);
  v12 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket delegate](self, "delegate"));
  v13 = v12;
  if ( v12 && (objc_opt_respondsToSelector(v12, "tcpSocket:didConnectToHost:port:") & 1) != 0 )
  {
    v14 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket tun](self, "tun"));
    v15 = objc_retainAutoreleasedReturnValue(-[NWTCPConnection endpoint](v14, "endpoint"));
    objc_release(v14);
    v16 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket delegateQueue](self, "delegateQueue"));
    block[0] = _NSConcreteStackBlock;
    block[1] = 3254779904LL;
    block[2] = sub_10015F42C;
    block[3] = &unk_100718890;
    v23 = objc_retain(v13);
    v24 = self;
    v25 = v15;
    v17 = objc_retain(v15);
    dispatch_async((dispatch_queue_t)v16, block);
    objc_release(v16);
    objc_release(v25);
    objc_release(v23);
    objc_release(v17);
  }
  objc_release(v13);
}
