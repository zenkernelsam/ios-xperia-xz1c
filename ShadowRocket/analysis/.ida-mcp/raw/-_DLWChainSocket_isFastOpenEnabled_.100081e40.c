// -[DLWChainSocket isFastOpenEnabled] @ 0x100081e40 size=0x78
bool __cdecl -[DLWChainSocket isFastOpenEnabled](DLWChainSocket *self, SEL a2)
{
  DLWTcpSocket *v3; // x19
  DLWTcpSocket *v4; // x21
  unsigned __int8 v5; // w20

  v3 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket socket](self, "socket"));
  if ( v3 )
  {
    v4 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket socket](self, "socket"));
    v5 = -[DLWTcpSocket isFastOpenEnabled](v4, "isFastOpenEnabled");
    objc_release(v4);
  }
  else
  {
    v5 = -[DLWChainSocket fastOpenEnabled](self, "fastOpenEnabled");
  }
  objc_release(v3);
  return v5;
}