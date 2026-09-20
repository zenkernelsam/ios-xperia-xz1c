// -[GCDAsyncUdpSocket notifyDidReceiveData:fromAddress:withFilterContext:] @ 0x100223f6c
void __cdecl -[GCDAsyncUdpSocket notifyDidReceiveData:fromAddress:withFilterContext:](
        GCDAsyncUdpSocket *self,
        SEL a2,
        id a3,
        id a4,
        id a5)
{
  id v8; // x19
  id v9; // x20
  id v10; // x21
  id WeakRetained; // x0
  void *v12; // x22
  NSObject *delegateQueue; // x24
  _QWORD block[4]; // [xsp+8h] [xbp-78h] BYREF
  id v15; // [xsp+28h] [xbp-58h]
  GCDAsyncUdpSocket *v16; // [xsp+30h] [xbp-50h]
  id v17; // [xsp+38h] [xbp-48h]
  id v18; // [xsp+40h] [xbp-40h]
  id v19; // [xsp+48h] [xbp-38h]

  v8 = objc_retain(a3);
  v9 = objc_retain(a4);
  v10 = objc_retain(a5);
  WeakRetained = objc_loadWeakRetained(&self->delegate);
  v12 = WeakRetained;
  if ( self->delegateQueue
    && (unsigned int)objc_msgSend(
                       WeakRetained,
                       "respondsToSelector:",
                       "udpSocket:didReceiveData:fromAddress:withFilterContext:") )
  {
    delegateQueue = (NSObject *)self->delegateQueue;
    block[0] = _NSConcreteStackBlock;
    block[1] = 3254779904LL;
    block[2] = sub_1002240A0;
    block[3] = &unk_10071E4D8;
    v15 = objc_retain(v12);
    v16 = self;
    v17 = objc_retain(v8);
    v18 = objc_retain(v9);
    v19 = objc_retain(v10);
    dispatch_async(delegateQueue, block);
    objc_release(v19);
    objc_release(v18);
    objc_release(v17);
    objc_release(v15);
  }
  objc_release(v12);
  objc_release(v10);
  objc_release(v9);
  objc_release(v8);
}
