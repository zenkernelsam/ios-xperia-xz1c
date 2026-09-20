// -[GCDAsyncUdpSocket notifyDidConnectToAddress:] @ 0x100223b3c
void __cdecl -[GCDAsyncUdpSocket notifyDidConnectToAddress:](GCDAsyncUdpSocket *self, SEL a2, id a3)
{
  id v4; // x19
  id WeakRetained; // x0
  void *v6; // x20
  void *v7; // x22
  NSObject *delegateQueue; // x23
  id v9; // x21
  _QWORD block[4]; // [xsp+8h] [xbp-68h] BYREF
  id v11; // [xsp+28h] [xbp-48h]
  GCDAsyncUdpSocket *v12; // [xsp+30h] [xbp-40h]
  id v13; // [xsp+38h] [xbp-38h]

  v4 = objc_retain(a3);
  WeakRetained = objc_loadWeakRetained(&self->delegate);
  v6 = WeakRetained;
  if ( self->delegateQueue
    && (unsigned int)objc_msgSend(WeakRetained, "respondsToSelector:", "udpSocket:didConnectToAddress:") )
  {
    v7 = objc_msgSend(v4, "copy");
    delegateQueue = (NSObject *)self->delegateQueue;
    block[0] = _NSConcreteStackBlock;
    block[1] = 3254779904LL;
    block[2] = sub_100223C30;
    block[3] = &unk_100718890;
    v11 = objc_retain(v6);
    v12 = self;
    v13 = v7;
    v9 = objc_retain(v7);
    dispatch_async(delegateQueue, block);
    objc_release(v13);
    objc_release(v11);
    objc_release(v9);
  }
  objc_release(v6);
  objc_release(v4);
}
