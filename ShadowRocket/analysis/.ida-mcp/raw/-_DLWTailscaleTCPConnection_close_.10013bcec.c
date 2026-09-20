// -[DLWTailscaleTCPConnection close] @ 0x10013bcec
void __cdecl -[DLWTailscaleTCPConnection close](DLWTailscaleTCPConnection *self, SEL a2)
{
  DLWChainSocket *v3; // x20
  DLWChainSocket *v4; // x20
  DLWChainSocket *v5; // x20

  if ( !-[DLWTailscaleTCPConnection closed](self, "closed") )
  {
    -[DLWTailscaleTCPConnection setClosed:](self, "setClosed:", 1);
    -[DLWTailscaleTCPConnection setReady:](self, "setReady:", 0);
    v3 = objc_retainAutoreleasedReturnValue(-[DLWTailscaleTCPConnection socket](self, "socket"));
    objc_release(v3);
    if ( v3 )
    {
      v4 = objc_retainAutoreleasedReturnValue(-[DLWTailscaleTCPConnection socket](self, "socket"));
      -[DLWChainSocket setDelegate:](v4, "setDelegate:", 0);
      objc_release(v4);
      v5 = objc_retainAutoreleasedReturnValue(-[DLWTailscaleTCPConnection socket](self, "socket"));
      -[DLWChainSocket disconnect](v5, "disconnect");
      objc_release(v5);
      -[DLWTailscaleTCPConnection setSocket:](self, "setSocket:", 0);
    }
  }
}
