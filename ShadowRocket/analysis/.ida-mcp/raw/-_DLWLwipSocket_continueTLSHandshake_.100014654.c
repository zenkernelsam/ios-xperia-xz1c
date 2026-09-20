// -[DLWLwipSocket continueTLSHandshake] @ 0x100014654 size=0x208
void __cdecl -[DLWLwipSocket continueTLSHandshake](DLWLwipSocket *self, SEL a2)
{
  __int64 *opensslContext; // x0
  __int64 v4; // x0
  NSDictionary *pendingTLSSettings; // x0
  id WeakRetained; // x0
  void *v7; // x20
  unsigned int flags; // w8
  NSObject *v9; // x21
  NSString *v10; // x21
  id v11; // x20
  NSString *v12; // x21
  unsigned __int16 v13; // w22
  NSObject *delegateQueue; // x23
  void **v15; // [xsp+0h] [xbp-A0h] BYREF
  __int64 v16; // [xsp+8h] [xbp-98h]
  __int64 (__fastcall *v17)(); // [xsp+10h] [xbp-90h]
  void *v18; // [xsp+18h] [xbp-88h]
  id v19; // [xsp+20h] [xbp-80h]
  DLWLwipSocket *v20; // [xsp+28h] [xbp-78h]
  _QWORD block[4]; // [xsp+30h] [xbp-70h] BYREF
  id v22; // [xsp+50h] [xbp-50h]
  DLWLwipSocket *v23; // [xsp+58h] [xbp-48h]
  id v24; // [xsp+60h] [xbp-40h]
  unsigned __int16 v25; // [xsp+68h] [xbp-38h]

  if ( (self->flags & 0x80) != 0 )
  {
    opensslContext = (__int64 *)self->opensslContext;
    if ( opensslContext )
    {
      v4 = OpenSSLHandshake(opensslContext);
      if ( (_DWORD)v4 != -9803 )
      {
        if ( (_DWORD)v4 )
        {
          v11 = objc_retainAutoreleasedReturnValue(-[DLWLwipSocket tlsErrorWithStatus:](self, "tlsErrorWithStatus:", v4));
          -[DLWLwipSocket closeWithError:](self, "closeWithError:", v11);
          objc_release(v11);
          return;
        }
        self->flags = self->flags & 0xFFFFFE7F | 0x100;
        pendingTLSSettings = self->pendingTLSSettings;
        self->pendingTLSSettings = 0;
        objc_release(pendingTLSSettings);
        WeakRetained = objc_loadWeakRetained((id *)&self->delegate);
        v7 = WeakRetained;
        flags = self->flags;
        self->flags = flags & 0xFFFFFDFF;
        if ( !self->delegateQueue || !WeakRetained )
          goto LABEL_14;
        if ( (flags & 0x200) != 0 )
        {
          if ( (objc_opt_respondsToSelector(WeakRetained, "lwipSocket:didConnectToHost:port:") & 1) != 0 )
          {
            v12 = objc_retainAutoreleasedReturnValue(-[DLWLwipSocket connectedHost](self, "connectedHost"));
            v13 = -[DLWLwipSocket connectedPort](self, "connectedPort");
            delegateQueue = (NSObject *)self->delegateQueue;
            block[0] = _NSConcreteStackBlock;
            block[1] = 3254779904LL;
            block[2] = sub_10001485C;
            block[3] = &unk_100718AF0;
            v22 = objc_retain(v7);
            v23 = self;
            v24 = v12;
            v25 = v13;
            v10 = objc_retain(v12);
            dispatch_async(delegateQueue, block);
            objc_release(v24);
            objc_release(v22);
            goto LABEL_13;
          }
        }
        else if ( (objc_opt_respondsToSelector(WeakRetained, "lwipSocketDidSecure:") & 1) != 0 )
        {
          v9 = (NSObject *)self->delegateQueue;
          v15 = _NSConcreteStackBlock;
          v16 = 3254779904LL;
          v17 = sub_100014880;
          v18 = &unk_1007186A0;
          v19 = objc_retain(v7);
          v20 = self;
          dispatch_async(v9, &v15);
          v10 = (NSString *)v19;
LABEL_13:
          objc_release(v10);
        }
LABEL_14:
        -[DLWLwipSocket fillTLSPlainBuffer](self, "fillTLSPlainBuffer", v15, v16, v17, v18);
        -[DLWLwipSocket fulfillReadRequests](self, "fulfillReadRequests");
        -[DLWLwipSocket drainWrites](self, "drainWrites");
        objc_release(v7);
      }
    }
  }
}