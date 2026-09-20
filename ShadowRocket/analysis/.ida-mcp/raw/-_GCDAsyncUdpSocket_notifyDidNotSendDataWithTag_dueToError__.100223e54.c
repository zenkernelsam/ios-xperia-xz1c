// -[GCDAsyncUdpSocket notifyDidNotSendDataWithTag:dueToError:] @ 0x100223e54
void __cdecl -[GCDAsyncUdpSocket notifyDidNotSendDataWithTag:dueToError:](
        GCDAsyncUdpSocket *self,
        SEL a2,
        signed __int64 a3,
        id a4)
{
  id v6; // x19
  id WeakRetained; // x0
  void *v8; // x20
  NSObject *delegateQueue; // x23
  _QWORD v10[4]; // [xsp+0h] [xbp-70h] BYREF
  id v11; // [xsp+20h] [xbp-50h]
  GCDAsyncUdpSocket *v12; // [xsp+28h] [xbp-48h]
  id v13; // [xsp+30h] [xbp-40h]
  signed __int64 v14; // [xsp+38h] [xbp-38h]

  v6 = objc_retain(a4);
  WeakRetained = objc_loadWeakRetained(&self->delegate);
  v8 = WeakRetained;
  if ( self->delegateQueue
    && (unsigned int)objc_msgSend(WeakRetained, "respondsToSelector:", "udpSocket:didNotSendDataWithTag:dueToError:") )
  {
    delegateQueue = (NSObject *)self->delegateQueue;
    v10[0] = _NSConcreteStackBlock;
    v10[1] = 3254779904LL;
    v10[2] = sub_100223F38;
    v10[3] = &unk_1007188F0;
    v11 = objc_retain(v8);
    v12 = self;
    v14 = a3;
    v13 = objc_retain(v6);
    dispatch_async(delegateQueue, v10);
    objc_release(v13);
    objc_release(v11);
  }
  objc_release(v8);
  objc_release(v6);
}
