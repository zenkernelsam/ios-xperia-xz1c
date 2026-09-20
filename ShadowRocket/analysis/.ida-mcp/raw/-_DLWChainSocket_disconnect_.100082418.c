// -[DLWChainSocket disconnect] @ 0x100082418 size=0x30
void __cdecl -[DLWChainSocket disconnect](DLWChainSocket *self, SEL a2)
{
  DLWTcpSocket *v2; // x19

  v2 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket socket](self, "socket"));
  -[DLWTcpSocket disconnect](v2, "disconnect");
  objc_release(v2);
}