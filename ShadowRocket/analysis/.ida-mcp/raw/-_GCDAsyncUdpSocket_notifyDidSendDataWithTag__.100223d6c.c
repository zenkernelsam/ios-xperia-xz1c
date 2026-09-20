// -[GCDAsyncUdpSocket notifyDidSendDataWithTag:] @ 0x100223d6c
void __cdecl -[GCDAsyncUdpSocket notifyDidSendDataWithTag:](GCDAsyncUdpSocket *self, SEL a2, signed __int64 a3)
{
  id WeakRetained; // x0
  void *v6; // x19
  NSObject *delegateQueue; // x22
  _QWORD block[4]; // [xsp+8h] [xbp-58h] BYREF
  id v9; // [xsp+28h] [xbp-38h]
  GCDAsyncUdpSocket *v10; // [xsp+30h] [xbp-30h]
  signed __int64 v11; // [xsp+38h] [xbp-28h]

  WeakRetained = objc_loadWeakRetained(&self->delegate);
  v6 = WeakRetained;
  if ( self->delegateQueue
    && (unsigned int)objc_msgSend(WeakRetained, "respondsToSelector:", "udpSocket:didSendDataWithTag:") )
  {
    delegateQueue = (NSObject *)self->delegateQueue;
    block[0] = _NSConcreteStackBlock;
    block[1] = 3254779904LL;
    block[2] = sub_100223E20;
    block[3] = &unk_100718920;
    v9 = objc_retain(v6);
    v10 = self;
    v11 = a3;
    dispatch_async(delegateQueue, block);
    objc_release(v9);
  }
  objc_release(v6);
}
