// -[DLWProxyTunnel bindSockets] @ 0x1000b0b84 size=0xf0
bool __cdecl -[DLWProxyTunnel bindSockets](DLWProxyTunnel *self, SEL a2)
{
  id v3; // x21
  void *v4; // x20
  unsigned __int8 v5; // w22
  id v6; // x21
  DLWInterfaceManager *v7; // x22
  _BOOL8 v8; // x23

  v3 = objc_retainAutoreleasedReturnValue(+[NSUserDefaults sharedUserDefaults](&OBJC_CLASS___NSUserDefaults, "sharedUserDefaults"));
  v4 = objc_msgSend(v3, "proxyServerPort");
  objc_release(v3);
  if ( (self->config & 0x20) != 0 )
  {
    v6 = objc_retainAutoreleasedReturnValue((id)sub_100161A64());
    if ( ((unsigned int)objc_msgSend(v6, "isEqualToString:", CFSTR("127.0.0.1")) & 1) != 0 )
    {
      v5 = 1;
    }
    else
    {
      v7 = objc_retainAutoreleasedReturnValue(+[DLWInterfaceManager sharedInstance](&OBJC_CLASS___DLWInterfaceManager, "sharedInstance"));
      v8 = -[DLWInterfaceManager isCellular](v7, "isCellular");
      objc_release(v7);
      v5 = -[DLWProxyTunnel socketBindOnAddress:port:cellular:](self, "socketBindOnAddress:port:cellular:", v6, v4, v8);
    }
    objc_release(v6);
  }
  else
  {
    v5 = 1;
  }
  return -[DLWProxyTunnel socketBindOnAddress:port:cellular:](
           self,
           "socketBindOnAddress:port:cellular:",
           CFSTR("localhost"),
           v4,
           0)
       & v5;
}