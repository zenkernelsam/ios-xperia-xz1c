// -[DLWTcpRelaySocket relaySocket:didReceiveData:] @ 0x1000b7998
void __cdecl -[DLWTcpRelaySocket relaySocket:didReceiveData:](DLWTcpRelaySocket *self, SEL a2, id a3, id a4)
{
  id v6; // x21
  DLWRelaySocket *v7; // x20
  DLWRelaySocket *v8; // x22
  id v9; // x20
  DLWRelaySocketDelegate *v10; // x21
  OS_dispatch_queue *v11; // x22
  _QWORD v12[4]; // [xsp+0h] [xbp-60h] BYREF
  id v13; // [xsp+20h] [xbp-40h]
  DLWTcpRelaySocket *v14; // [xsp+28h] [xbp-38h]
  id v15; // [xsp+30h] [xbp-30h]
  __int64 v16; // [xsp+38h] [xbp-28h] BYREF

  v6 = objc_retain(a4);
  v7 = (DLWRelaySocket *)objc_retain(a3);
  v8 = objc_retainAutoreleasedReturnValue(-[DLWTcpRelaySocket udpRelaySocket](self, "udpRelaySocket"));
  objc_release(v7);
  objc_release(v8);
  if ( v8 == v7 )
  {
    -[DLWRelaySocket setLastActive:](self, "setLastActive:", CFAbsoluteTimeGetCurrent());
    -[DLWTimerRelaySocket updateIdle](self, "updateIdle");
    v16 = 0;
    v9 = objc_retainAutoreleasedReturnValue(-[DLWTcpRelaySocket udpTransportReadData:state:](self, "udpTransportReadData:state:", v6, &v16));
    objc_release(v6);
    if ( (v16 & 2) != 0 )
    {
      -[DLWRelaySocket notifyDelegateDidClose](self, "notifyDelegateDidClose");
      -[DLWTcpRelaySocket close](self, "close");
    }
    else
    {
      v10 = objc_retainAutoreleasedReturnValue(-[DLWRelaySocket delegate](self, "delegate"));
      if ( objc_msgSend(v9, "length") && v10 )
      {
        -[DLWRelaySocket setReceive:](
          self,
          "setReceive:",
          (char *)objc_msgSend(v9, "length") + -[DLWRelaySocket receive](self, "receive"));
        v11 = objc_retainAutoreleasedReturnValue(-[DLWRelaySocket queue](self, "queue"));
        v12[0] = _NSConcreteStackBlock;
        v12[1] = 3254779904LL;
        v12[2] = sub_1000B7B3C;
        v12[3] = &unk_100718890;
        v13 = objc_retain(v10);
        v14 = self;
        v15 = objc_retain(v9);
        dispatch_async((dispatch_queue_t)v11, v12);
        objc_release(v11);
        objc_release(v15);
        objc_release(v13);
      }
      objc_release(v10);
    }
  }
  else
  {
    v9 = v6;
  }
  objc_release(v9);
}
