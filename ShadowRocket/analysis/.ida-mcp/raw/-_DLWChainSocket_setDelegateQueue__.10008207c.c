// -[DLWChainSocket setDelegateQueue:] @ 0x10008207c size=0x84
void __cdecl -[DLWChainSocket setDelegateQueue:](DLWChainSocket *self, SEL a2, id a3)
{
  id v4; // x19
  DLWTcpSocket *v5; // x21
  OS_dispatch_queue *v6; // x21

  v4 = objc_retain(a3);
  v5 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket socket](self, "socket"));
  -[DLWTcpSocket setDelegateQueue:](v5, "setDelegateQueue:", v4);
  objc_release(v5);
  v6 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket releaseQueue](self, "releaseQueue"));
  objc_release(v6);
  if ( v4 && !v6 )
    -[DLWChainSocket setReleaseQueue:](self, "setReleaseQueue:", v4);
  objc_release(v4);
}