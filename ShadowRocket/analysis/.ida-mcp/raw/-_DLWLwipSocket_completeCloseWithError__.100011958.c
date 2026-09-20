// -[DLWLwipSocket completeCloseWithError:] @ 0x100011958 size=0x23c
void __cdecl -[DLWLwipSocket completeCloseWithError:](DLWLwipSocket *self, SEL a2, id a3)
{
  id v4; // x19
  OpenSSLContext *opensslContext; // x0
  unsigned int flags; // w21
  unsigned int v7; // w22
  NSDictionary *pendingTLSSettings; // x0
  NSError *pendingCloseError; // x0
  id gracefulCloseRetainer; // x0
  NSObject *socketQueue; // x0
  id WeakRetained; // x21
  DLWLwipSocket *v13; // x0
  DLWLwipSocket *v14; // x22
  NSObject *delegateQueue; // x20
  _QWORD v16[4]; // [xsp+0h] [xbp-C0h] BYREF
  id v17; // [xsp+20h] [xbp-A0h]
  id v18; // [xsp+28h] [xbp-98h]
  id v19; // [xsp+30h] [xbp-90h]
  _QWORD block[5]; // [xsp+38h] [xbp-88h] BYREF
  __int64 v21; // [xsp+60h] [xbp-60h] BYREF
  __int64 *v22; // [xsp+68h] [xbp-58h]
  __int64 v23; // [xsp+70h] [xbp-50h]
  __int64 (__fastcall *v24)(); // [xsp+78h] [xbp-48h]
  __int64 (__fastcall *v25)(); // [xsp+80h] [xbp-40h]
  id v26; // [xsp+88h] [xbp-38h]

  v4 = objc_retain(a3);
  -[DLWLwipSocket removeTCPFlowForPcb:](self, "removeTCPFlowForPcb:", self->pcb4);
  -[DLWLwipSocket removeTCPFlowForPcb:](self, "removeTCPFlowForPcb:", self->pcb6);
  -[DLWLwipSocket endConnectTimeout](self, "endConnectTimeout");
  -[DLWLwipSocket endReadTimeout](self, "endReadTimeout");
  -[DLWLwipSocket endWriteTimeout](self, "endWriteTimeout");
  opensslContext = self->opensslContext;
  if ( opensslContext )
  {
    OpenSSLFree(opensslContext);
    self->opensslContext = 0;
  }
  flags = self->flags;
  v7 = flags & 0x20;
  -[DLWLwipSocket markActiveSocketClosed](self, "markActiveSocketClosed");
  -[NSMutableArray removeAllObjects](self->readQueue, "removeAllObjects");
  -[NSMutableArray removeAllObjects](self->writeQueue, "removeAllObjects");
  -[NSMutableData setLength:](self->tlsPlainBuffer, "setLength:", 0);
  pendingTLSSettings = self->pendingTLSSettings;
  self->pendingTLSSettings = 0;
  objc_release(pendingTLSSettings);
  pendingCloseError = self->pendingCloseError;
  self->pendingCloseError = 0;
  objc_release(pendingCloseError);
  -[DLWLwipSocket clearIncomingPbufQueue](self, "clearIncomingPbufQueue");
  self->flags = v7;
  v21 = 0;
  v22 = &v21;
  v23 = 0x3032000000LL;
  v24 = sub_10000EA6C;
  v25 = sub_10000EA7C;
  v26 = objc_retain(self->gracefulCloseRetainer);
  gracefulCloseRetainer = self->gracefulCloseRetainer;
  self->gracefulCloseRetainer = 0;
  objc_release(gracefulCloseRetainer);
  if ( v22[5] )
  {
    socketQueue = (NSObject *)self->socketQueue;
    block[0] = _NSConcreteStackBlock;
    block[1] = 3254779904LL;
    block[2] = sub_100011BAC;
    block[3] = &unk_100718B20;
    block[4] = &v21;
    dispatch_async(socketQueue, block);
  }
  if ( (flags & 1) != 0 )
  {
    WeakRetained = objc_loadWeakRetained((id *)&self->delegate);
    if ( v7 )
      v13 = 0;
    else
      v13 = self;
    v14 = objc_retain(v13);
    if ( self->delegateQueue
      && WeakRetained
      && (objc_opt_respondsToSelector(WeakRetained, "lwipSocketDidDisconnect:withError:") & 1) != 0 )
    {
      delegateQueue = (NSObject *)self->delegateQueue;
      v16[0] = _NSConcreteStackBlock;
      v16[1] = 3254779904LL;
      v16[2] = sub_100011BDC;
      v16[3] = &unk_100718890;
      v17 = objc_retain(WeakRetained);
      v18 = objc_retain(v14);
      v19 = objc_retain(v4);
      dispatch_async(delegateQueue, v16);
      objc_release(v19);
      objc_release(v18);
      objc_release(v17);
    }
    objc_release(v14);
    objc_release(WeakRetained);
  }
  _Block_object_dispose(&v21, 8);
  objc_release(v26);
  objc_release(v4);
}