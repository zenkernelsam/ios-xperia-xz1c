// -[DLWChainSocket notifyChainTransportFailureWithError:] @ 0x100083184 size=0x17c
void __cdecl -[DLWChainSocket notifyChainTransportFailureWithError:](DLWChainSocket *self, SEL a2, id a3)
{
  id v4; // x19
  DLWTcpSocket *v5; // x22
  DLWTcpSocketDelegate *v6; // x0
  DLWTcpSocketDelegate *v7; // x23
  DLWTcpSocketDelegate *v8; // x0
  DLWTcpSocketDelegate *v9; // x20
  DLWTcpSocket *v10; // x21
  NSObject *v11; // x22
  _QWORD block[4]; // [xsp+8h] [xbp-68h] BYREF
  id v13; // [xsp+28h] [xbp-48h]
  id v14; // [xsp+30h] [xbp-40h]
  id v15; // [xsp+38h] [xbp-38h]

  v4 = objc_retain(a3);
  v5 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket socket](self, "socket"));
  v6 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket delegate](v5, "delegate"));
  v7 = v6;
  if ( v6 )
    v8 = objc_retain(v6);
  else
    v8 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket lastDelegate](self, "lastDelegate"));
  v9 = v8;
  objc_release(v7);
  objc_release(v5);
  if ( (objc_opt_respondsToSelector(v9, "tcpSocketDidDisconnect:withError:") & 1) != 0 )
  {
    v10 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket socket](self, "socket"));
    v11 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket delegateQueue](v10, "delegateQueue"));
    if ( v11 )
    {
      block[0] = _NSConcreteStackBlock;
      block[1] = 3254779904LL;
      block[2] = sub_100083300;
      block[3] = &unk_100718890;
      v13 = objc_retain(v9);
      v14 = objc_retain(v10);
      v15 = objc_retain(v4);
      dispatch_async(v11, block);
      objc_release(v15);
      objc_release(v14);
      objc_release(v13);
    }
    else
    {
      -[DLWTcpSocketDelegate tcpSocketDidDisconnect:withError:](v9, "tcpSocketDidDisconnect:withError:", v10, v4);
    }
    objc_release(v11);
    objc_release(v10);
  }
  objc_release(v9);
  objc_release(v4);
}