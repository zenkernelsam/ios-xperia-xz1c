// -[DLWChainSocket localAddress] @ 0x100082f14 size=0x44
id __cdecl -[DLWChainSocket localAddress](DLWChainSocket *self, SEL a2)
{
  DLWTcpSocket *v2; // x19
  id v3; // x20

  v2 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket socket](self, "socket"));
  v3 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket localAddress](v2, "localAddress"));
  objc_release(v2);
  return objc_autoreleaseReturnValue(v3);
}