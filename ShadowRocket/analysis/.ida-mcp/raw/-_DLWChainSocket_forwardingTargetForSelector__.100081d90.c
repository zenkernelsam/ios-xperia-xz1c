// -[DLWChainSocket forwardingTargetForSelector:] @ 0x100081d90 size=0x94
id __cdecl -[DLWChainSocket forwardingTargetForSelector:](DLWChainSocket *self, SEL a2, SEL a3)
{
  DLWTcpSocket *v5; // x21
  char v6; // w22
  id v8; // x0
  objc_super v9; // [xsp+0h] [xbp-30h] BYREF

  v5 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket socket](self, "socket"));
  v6 = objc_opt_respondsToSelector(v5, a3);
  objc_release(v5);
  if ( (v6 & 1) != 0 )
    return objc_autoreleaseReturnValue(objc_retainAutoreleasedReturnValue(-[DLWChainSocket socket](self, "socket")));
  v9.receiver = self;
  v9.super_class = (Class)&OBJC_CLASS___DLWChainSocket;
  v8 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket forwardingTargetForSelector:](&v9, "forwardingTargetForSelector:", a3));
  return objc_autoreleaseReturnValue(v8);
}