// -[DLWChainSocket respondsToSelector:] @ 0x100081d14 size=0x7c
bool __cdecl -[DLWChainSocket respondsToSelector:](DLWChainSocket *self, SEL a2, SEL a3)
{
  char v5; // w19
  DLWTcpSocket *v6; // x20
  objc_super v8; // [xsp+0h] [xbp-20h] BYREF

  v8.receiver = self;
  v8.super_class = (Class)&OBJC_CLASS___DLWChainSocket;
  if ( -[DLWChainSocket respondsToSelector:](&v8, "respondsToSelector:") )
  {
    v5 = 1;
  }
  else
  {
    v6 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket socket](self, "socket"));
    v5 = objc_opt_respondsToSelector(v6, a3);
    objc_release(v6);
  }
  return v5 & 1;
}