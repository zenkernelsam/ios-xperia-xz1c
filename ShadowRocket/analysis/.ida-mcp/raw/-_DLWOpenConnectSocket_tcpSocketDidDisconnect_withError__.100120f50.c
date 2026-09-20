// -[DLWOpenConnectSocket tcpSocketDidDisconnect:withError:] @ 0x100120f50
void __cdecl -[DLWOpenConnectSocket tcpSocketDidDisconnect:withError:](
        DLWOpenConnectSocket *self,
        SEL a2,
        id a3,
        id a4)
{
  id v5; // x20
  DLWChainSocket *v6; // x21
  unsigned int v7; // w22

  v5 = objc_retain(a3);
  v6 = objc_retainAutoreleasedReturnValue(-[DLWOpenConnectSocket socket](self, "socket"));
  v7 = -[DLWChainSocket isEqualSocket:](v6, "isEqualSocket:", v5);
  objc_release(v5);
  objc_release(v6);
  if ( v7 )
    -[DLWOpenConnectSocket closeWithReason:](self, "closeWithReason:", CFSTR("receive eof or disconnect"));
}
