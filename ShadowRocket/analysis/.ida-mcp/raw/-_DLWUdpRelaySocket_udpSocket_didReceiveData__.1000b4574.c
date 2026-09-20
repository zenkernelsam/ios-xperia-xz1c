// -[DLWUdpRelaySocket udpSocket:didReceiveData:] @ 0x1000b4574
void __cdecl -[DLWUdpRelaySocket udpSocket:didReceiveData:](DLWUdpRelaySocket *self, SEL a2, id a3, id a4)
{
  id v5; // x19
  DLWServer *v6; // x22
  DLWNetworkUsage *v7; // x21
  void *v8; // x2
  DLWRelay *v9; // x21
  DLWRelay *v10; // x21
  void *v11; // x22
  id v12; // x23
  DLWRelaySocketDelegate *v13; // x21
  OS_dispatch_queue *v14; // x22
  _QWORD block[4]; // [xsp+8h] [xbp-78h] BYREF
  id v16; // [xsp+28h] [xbp-58h]
  DLWUdpRelaySocket *v17; // [xsp+30h] [xbp-50h]
  id v18; // [xsp+38h] [xbp-48h]
  id v19; // [xsp+40h] [xbp-40h] BYREF
  _BYTE v20[2]; // [xsp+4Eh] [xbp-32h] BYREF

  v5 = objc_retain(a4);
  v6 = objc_retainAutoreleasedReturnValue(-[DLWRelaySocket server](self, "server"));
  objc_release(v6);
  v7 = objc_retainAutoreleasedReturnValue(+[DLWNetworkUsage sharedInstance](&OBJC_CLASS___DLWNetworkUsage, "sharedInstance"));
  v8 = objc_msgSend(v5, "length");
  if ( v6 )
  {
    -[DLWNetworkUsage proxyInBytes:](v7, "proxyInBytes:", v8);
    objc_release(v7);
    v9 = objc_retainAutoreleasedReturnValue(-[DLWRelaySocket relay](self, "relay"));
    objc_release(v9);
    if ( v9 )
    {
      v10 = objc_retainAutoreleasedReturnValue(-[DLWRelaySocket relay](self, "relay"));
      v19 = 0;
      v11 = objc_retainAutoreleasedReturnValue(-[DLWRelay decryptData:host:port:](v10, "decryptData:host:port:", v5, &v19, v20));
      v12 = objc_retain(v19);
      objc_release(v5);
      objc_release(v10);
      objc_release(v12);
      v5 = v11;
    }
  }
  else
  {
    -[DLWNetworkUsage directInBytes:](v7, "directInBytes:", v8);
    objc_release(v7);
  }
  -[DLWRelaySocket setReceive:](
    self,
    "setReceive:",
    (char *)objc_msgSend(v5, "length") + -[DLWRelaySocket receive](self, "receive"));
  v13 = objc_retainAutoreleasedReturnValue(-[DLWRelaySocket delegate](self, "delegate"));
  if ( v13 )
  {
    v14 = objc_retainAutoreleasedReturnValue(-[DLWRelaySocket queue](self, "queue"));
    block[0] = _NSConcreteStackBlock;
    block[1] = 3254779904LL;
    block[2] = sub_1000B4750;
    block[3] = &unk_100718890;
    v16 = objc_retain(v13);
    v17 = self;
    v18 = objc_retain(v5);
    dispatch_async((dispatch_queue_t)v14, block);
    objc_release(v14);
    objc_release(v18);
    objc_release(v16);
  }
  objc_release(v13);
  objc_release(v5);
}
