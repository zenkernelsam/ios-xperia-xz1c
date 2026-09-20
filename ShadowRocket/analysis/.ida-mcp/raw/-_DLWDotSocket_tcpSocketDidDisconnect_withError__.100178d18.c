// -[DLWDotSocket tcpSocketDidDisconnect:withError:] @ 0x100178d18 size=0x180
void __cdecl -[DLWDotSocket tcpSocketDidDisconnect:withError:](DLWDotSocket *self, SEL a2, id a3, id a4)
{
  id v6; // x19
  id v7; // x0
  void *v8; // x20
  __CFString *v9; // x22
  double Current; // d8
  double v11; // d0
  double v12; // d8
  DLWChainSocket *v13; // x22
  DLWChainSocket *v14; // x22
  DLWChainSocket *v15; // x22
  void *v16; // x22

  v6 = objc_retain(a3);
  v7 = objc_retain(a4);
  v8 = v7;
  if ( v7 )
  {
    v9 = objc_retainAutoreleasedReturnValue(objc_msgSend(v7, "domain"));
    if ( v9 == CFSTR("GCDAsyncSocketErrorDomain") && objc_msgSend(v8, "code") == (void *)7 )
    {
      Current = CFAbsoluteTimeGetCurrent();
      -[DLWDotSocket lastActive](self, "lastActive");
      v12 = Current - v11;
      objc_release(v9);
      if ( v12 < 2.0 )
        -[DLWDotSocket setUpgraded:](self, "setUpgraded:", 4);
    }
    else
    {
      objc_release(v9);
    }
  }
  v13 = objc_retainAutoreleasedReturnValue(-[DLWDobSocket socket](self, "socket"));
  objc_release(v13);
  if ( v13 )
  {
    v14 = objc_retainAutoreleasedReturnValue(-[DLWDobSocket socket](self, "socket"));
    -[DLWChainSocket setDelegate:](v14, "setDelegate:", 0);
    objc_release(v14);
    v15 = objc_retainAutoreleasedReturnValue(-[DLWDobSocket socket](self, "socket"));
    -[DLWChainSocket removeSocket:](v15, "removeSocket:", v6);
    objc_release(v15);
    -[DLWDobSocket setSocket:](self, "setSocket:", 0);
  }
  if ( v8 )
  {
    v16 = objc_retainAutoreleasedReturnValue(objc_msgSend(v8, "localizedDescription"));
    -[DLWDotSocket closeWithReason:](self, "closeWithReason:", v16);
    objc_release(v16);
  }
  else
  {
    -[DLWDotSocket closeWithReason:](self, "closeWithReason:", CFSTR("none"));
  }
  objc_release(v8);
  objc_release(v6);
}