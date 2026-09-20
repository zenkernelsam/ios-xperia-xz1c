// -[GCDAsyncUdpSocket notifyDidCloseWithError:] @ 0x1002240d8
void __cdecl -[GCDAsyncUdpSocket notifyDidCloseWithError:](GCDAsyncUdpSocket *self, SEL a2, id a3)
{
  id v4; // x19
  id WeakRetained; // x0
  void *v6; // x20
  NSObject *delegateQueue; // x22
  _QWORD block[4]; // [xsp+8h] [xbp-58h] BYREF
  id v9; // [xsp+28h] [xbp-38h]
  GCDAsyncUdpSocket *v10; // [xsp+30h] [xbp-30h]
  id v11; // [xsp+38h] [xbp-28h]

  v4 = objc_retain(a3);
  WeakRetained = objc_loadWeakRetained(&self->delegate);
  v6 = WeakRetained;
  if ( self->delegateQueue
    && (unsigned int)objc_msgSend(WeakRetained, "respondsToSelector:", "udpSocketDidClose:withError:") )
  {
    delegateQueue = (NSObject *)self->delegateQueue;
    block[0] = _NSConcreteStackBlock;
    block[1] = 3254779904LL;
    block[2] = sub_1002241AC;
    block[3] = &unk_100718890;
    v9 = objc_retain(v6);
    v10 = self;
    v11 = objc_retain(v4);
    dispatch_async(delegateQueue, block);
    objc_release(v11);
    objc_release(v9);
  }
  objc_release(v6);
  objc_release(v4);
}
