// -[DLWTcpRelaySocket udpSocket:didReceiveData:] @ 0x1000b74d8
void __cdecl -[DLWTcpRelaySocket udpSocket:didReceiveData:](DLWTcpRelaySocket *self, SEL a2, id a3, id a4)
{
  id v5; // x21
  DLWNetworkUsage *v6; // x20
  id v7; // x20
  DLWRelaySocketDelegate *v8; // x21
  DLWRelay *v9; // x22
  DLWRelay *v10; // x22
  void *v11; // x23
  id v12; // x24
  OS_dispatch_queue *v13; // x22
  _QWORD v14[4]; // [xsp+0h] [xbp-80h] BYREF
  id v15; // [xsp+20h] [xbp-60h]
  DLWTcpRelaySocket *v16; // [xsp+28h] [xbp-58h]
  id v17; // [xsp+30h] [xbp-50h]
  id v18; // [xsp+38h] [xbp-48h] BYREF
  _BYTE v19[2]; // [xsp+46h] [xbp-3Ah] BYREF
  __int64 v20; // [xsp+48h] [xbp-38h] BYREF

  v5 = objc_retain(a4);
  -[DLWRelaySocket setLastActive:](self, "setLastActive:", CFAbsoluteTimeGetCurrent());
  -[DLWTimerRelaySocket updateIdle](self, "updateIdle");
  v6 = objc_retainAutoreleasedReturnValue(+[DLWNetworkUsage sharedInstance](&OBJC_CLASS___DLWNetworkUsage, "sharedInstance"));
  -[DLWNetworkUsage proxyInBytes:](v6, "proxyInBytes:", objc_msgSend(v5, "length"));
  objc_release(v6);
  v20 = 0;
  v7 = objc_retainAutoreleasedReturnValue(-[DLWTcpRelaySocket udpTransportReadData:state:](self, "udpTransportReadData:state:", v5, &v20));
  objc_release(v5);
  v8 = objc_retainAutoreleasedReturnValue(-[DLWRelaySocket delegate](self, "delegate"));
  if ( objc_msgSend(v7, "length") && v8 )
  {
    -[DLWRelaySocket setReceive:](
      self,
      "setReceive:",
      (char *)objc_msgSend(v7, "length") + -[DLWRelaySocket receive](self, "receive"));
    v9 = objc_retainAutoreleasedReturnValue(-[DLWRelaySocket relay](self, "relay"));
    objc_release(v9);
    if ( v9 )
    {
      v10 = objc_retainAutoreleasedReturnValue(-[DLWRelaySocket relay](self, "relay"));
      v18 = 0;
      v11 = objc_retainAutoreleasedReturnValue(-[DLWRelay decryptData:host:port:](v10, "decryptData:host:port:", v7, &v18, v19));
      v12 = objc_retain(v18);
      objc_release(v7);
      objc_release(v10);
      objc_release(v12);
      v7 = v11;
    }
    v13 = objc_retainAutoreleasedReturnValue(-[DLWRelaySocket queue](self, "queue"));
    v14[0] = _NSConcreteStackBlock;
    v14[1] = 3254779904LL;
    v14[2] = sub_1000B76D4;
    v14[3] = &unk_100718890;
    v15 = objc_retain(v8);
    v16 = self;
    v7 = objc_retain(v7);
    v17 = v7;
    dispatch_async((dispatch_queue_t)v13, v14);
    objc_release(v13);
    objc_release(v17);
    objc_release(v15);
  }
  objc_release(v8);
  objc_release(v7);
}
