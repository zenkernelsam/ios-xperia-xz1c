// -[DLWRelaySocket notifyDelegateDidConnectToAddress:async:] @ 0x1000b2560
void __cdecl -[DLWRelaySocket notifyDelegateDidConnectToAddress:async:](DLWRelaySocket *self, SEL a2, id a3, bool a4)
{
  _BOOL4 v4; // w22
  id v6; // x19
  DLWRelaySocketDelegate *v7; // x0
  DLWRelaySocketDelegate *v8; // x20
  OS_dispatch_queue *v9; // x22
  _QWORD block[4]; // [xsp+8h] [xbp-58h] BYREF
  id v11; // [xsp+28h] [xbp-38h]
  DLWRelaySocket *v12; // [xsp+30h] [xbp-30h]
  id v13; // [xsp+38h] [xbp-28h]

  v4 = a4;
  v6 = objc_retain(a3);
  v7 = objc_retainAutoreleasedReturnValue(-[DLWRelaySocket delegate](self, "delegate"));
  v8 = v7;
  if ( v7 && (objc_opt_respondsToSelector(v7, "relaySocket:didConnectToAddress:") & 1) != 0 )
  {
    if ( v4 )
    {
      v9 = objc_retainAutoreleasedReturnValue(-[DLWRelaySocket queue](self, "queue"));
      block[0] = _NSConcreteStackBlock;
      block[1] = 3254779904LL;
      block[2] = sub_1000B266C;
      block[3] = &unk_100718890;
      v11 = objc_retain(v8);
      v12 = self;
      v13 = objc_retain(v6);
      dispatch_async((dispatch_queue_t)v9, block);
      objc_release(v9);
      objc_release(v13);
      objc_release(v11);
    }
    else
    {
      -[DLWRelaySocketDelegate relaySocket:didConnectToAddress:](v8, "relaySocket:didConnectToAddress:", self, v6);
    }
  }
  objc_release(v8);
  objc_release(v6);
}
