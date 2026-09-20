// -[DLWLwipSocket didConnect:] @ 0x100010c44 size=0x1bc
void __cdecl -[DLWLwipSocket didConnect:](DLWLwipSocket *self, SEL a2, int a3)
{
  __int64 v3; // x29
  __int64 v4; // x30
  NSString *v6; // x20
  unsigned __int16 v7; // w22
  id WeakRetained; // x0
  void *v9; // x21
  NSObject *delegateQueue; // x23
  char v11; // w0
  id *v12; // x24
  id *v13; // x25
  void ***v14; // x1
  void **v15; // [xsp+0h] [xbp-D0h] BYREF
  __int64 v16; // [xsp+8h] [xbp-C8h]
  __int64 (__fastcall *v17)(); // [xsp+10h] [xbp-C0h]
  void *v18; // [xsp+18h] [xbp-B8h]
  _QWORD v19[2]; // [xsp+20h] [xbp-B0h] BYREF
  NSString *v20; // [xsp+30h] [xbp-A0h] BYREF
  unsigned __int16 v21; // [xsp+38h] [xbp-98h]
  _QWORD v22[4]; // [xsp+40h] [xbp-90h] BYREF
  _QWORD v23[2]; // [xsp+60h] [xbp-70h] BYREF
  NSString *v24; // [xsp+70h] [xbp-60h] BYREF
  unsigned __int16 v25; // [xsp+78h] [xbp-58h]
  __int64 v26; // [xsp+C0h] [xbp-10h]
  __int64 v27; // [xsp+C8h] [xbp-8h]

  if ( self->stateIndex == a3 )
  {
    v26 = v3;
    v27 = v4;
    self->flags |= 2u;
    -[DLWLwipSocket endConnectTimeout](self, "endConnectTimeout");
    v6 = objc_retainAutoreleasedReturnValue(-[DLWLwipSocket connectedHost](self, "connectedHost"));
    v7 = -[DLWLwipSocket connectedPort](self, "connectedPort");
    WeakRetained = objc_loadWeakRetained((id *)&self->delegate);
    v9 = WeakRetained;
    delegateQueue = (NSObject *)self->delegateQueue;
    if ( delegateQueue
      && WeakRetained
      && (v11 = objc_opt_respondsToSelector(WeakRetained, "tlsSettingsForLwipSocket:"),
          delegateQueue = (NSObject *)self->delegateQueue,
          (v11 & 1) != 0) )
    {
      v22[0] = _NSConcreteStackBlock;
      v22[1] = 3254779904LL;
      v22[2] = sub_100010E00;
      v22[3] = &unk_100718AF0;
      v12 = (id *)v23;
      v23[0] = objc_retain(v9);
      v23[1] = self;
      v13 = (id *)&v24;
      v24 = objc_retain(v6);
      v25 = v7;
      v14 = (void ***)v22;
    }
    else
    {
      if ( !delegateQueue || !v9 || (objc_opt_respondsToSelector(v9, "lwipSocket:didConnectToHost:port:") & 1) == 0 )
        goto LABEL_11;
      delegateQueue = (NSObject *)self->delegateQueue;
      v15 = _NSConcreteStackBlock;
      v16 = 3254779904LL;
      v17 = sub_100010E88;
      v18 = &unk_100718AF0;
      v12 = (id *)v19;
      v19[0] = objc_retain(v9);
      v19[1] = self;
      v13 = (id *)&v20;
      v20 = objc_retain(v6);
      v21 = v7;
      v14 = &v15;
    }
    dispatch_async(delegateQueue, v14);
    objc_release(*v13);
    objc_release(*v12);
LABEL_11:
    -[DLWLwipSocket fulfillReadRequests](self, "fulfillReadRequests", v15, v16, v17, v18);
    -[DLWLwipSocket drainWrites](self, "drainWrites");
    -[DLWLwipSocket maybeCloseAfterWrites](self, "maybeCloseAfterWrites");
    objc_release(v9);
    objc_release(v6);
  }
}