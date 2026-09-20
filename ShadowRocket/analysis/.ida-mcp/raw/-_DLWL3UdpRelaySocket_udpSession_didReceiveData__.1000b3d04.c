// -[DLWL3UdpRelaySocket udpSession:didReceiveData:] @ 0x1000b3d04 size=0x110
void __cdecl -[DLWL3UdpRelaySocket udpSession:didReceiveData:](DLWL3UdpRelaySocket *self, SEL a2, id a3, id a4)
{
  id v5; // x19
  DLWRelaySocketDelegate *v6; // x21
  OS_dispatch_queue *v7; // x22
  _QWORD block[4]; // [xsp+8h] [xbp-58h] BYREF
  id v9; // [xsp+28h] [xbp-38h]
  DLWL3UdpRelaySocket *v10; // [xsp+30h] [xbp-30h]
  id v11; // [xsp+38h] [xbp-28h]

  v5 = objc_retain(a4);
  -[DLWRelaySocket setLastActive:](self, "setLastActive:", CFAbsoluteTimeGetCurrent());
  -[DLWTimerRelaySocket updateIdle](self, "updateIdle");
  -[DLWRelaySocket setReceive:](
    self,
    "setReceive:",
    (char *)objc_msgSend(v5, "length") + -[DLWRelaySocket receive](self, "receive"));
  v6 = objc_retainAutoreleasedReturnValue(-[DLWRelaySocket delegate](self, "delegate"));
  if ( v6 )
  {
    v7 = objc_retainAutoreleasedReturnValue(-[DLWRelaySocket queue](self, "queue"));
    block[0] = _NSConcreteStackBlock;
    block[1] = 3254779904LL;
    block[2] = sub_1000B3E14;
    block[3] = &unk_100718890;
    v9 = objc_retain(v6);
    v10 = self;
    v11 = objc_retain(v5);
    dispatch_async((dispatch_queue_t)v7, block);
    objc_release(v7);
    objc_release(v11);
    objc_release(v9);
  }
  objc_release(v6);
  objc_release(v5);
}