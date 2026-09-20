// -[DLWQuicSocket didHandshake] @ 0x100040748
void __cdecl -[DLWQuicSocket didHandshake](DLWQuicSocket *self, SEL a2)
{
  NSString *v3; // x20
  unsigned __int16 v4; // w22
  id WeakRetained; // x0
  void *v6; // x21
  NSObject *v7; // x22
  id *v8; // x24
  NSObject *delegateQueue; // x23
  void **v10; // [xsp+0h] [xbp-A0h] BYREF
  __int64 v11; // [xsp+8h] [xbp-98h]
  __int64 (__fastcall *v12)(); // [xsp+10h] [xbp-90h]
  void *v13; // [xsp+18h] [xbp-88h]
  _QWORD v14[2]; // [xsp+20h] [xbp-80h] BYREF
  _QWORD block[4]; // [xsp+30h] [xbp-70h] BYREF
  _QWORD v16[2]; // [xsp+50h] [xbp-50h] BYREF
  id v17; // [xsp+60h] [xbp-40h]
  unsigned __int16 v18; // [xsp+68h] [xbp-38h]

  self->flags = self->flags & 0xFFFFC3FF | 0x2000;
  v3 = objc_retainAutoreleasedReturnValue(-[DLWQuicSocket connectedHost](self, "connectedHost"));
  v4 = -[DLWQuicSocket connectedPort](self, "connectedPort");
  WeakRetained = objc_loadWeakRetained((id *)&self->delegate);
  v6 = WeakRetained;
  if ( self->delegateQueue )
  {
    if ( (self->flags & 0x40000) != 0 )
    {
      if ( v3 && (objc_opt_respondsToSelector(WeakRetained, "quicSocket:didConnectToHost:port:") & 1) != 0 )
      {
        delegateQueue = (NSObject *)self->delegateQueue;
        block[0] = _NSConcreteStackBlock;
        block[1] = 3254779904LL;
        block[2] = sub_1000408E4;
        block[3] = &unk_100718AF0;
        v8 = (id *)v16;
        v16[0] = objc_retain(v6);
        v16[1] = self;
        v17 = objc_retain(v3);
        v18 = v4;
        dispatch_async(delegateQueue, block);
        objc_release(v17);
        goto LABEL_8;
      }
    }
    else if ( (objc_opt_respondsToSelector(WeakRetained, "quicSocketDidSecure:") & 1) != 0 )
    {
      v7 = (NSObject *)self->delegateQueue;
      v10 = _NSConcreteStackBlock;
      v11 = 3254779904LL;
      v12 = sub_10004091C;
      v13 = &unk_1007186A0;
      v8 = (id *)v14;
      v14[0] = objc_retain(v6);
      v14[1] = self;
      dispatch_async(v7, &v10);
LABEL_8:
      objc_release(*v8);
    }
  }
  -[DLWQuicSocket endCurrentRead](self, "endCurrentRead", v10, v11, v12, v13);
  -[DLWQuicSocket endCurrentWrite](self, "endCurrentWrite");
  -[DLWQuicSocket maybeDequeueRead](self, "maybeDequeueRead");
  -[DLWQuicSocket maybeDequeueWrite](self, "maybeDequeueWrite");
  objc_release(v6);
  objc_release(v3);
}
