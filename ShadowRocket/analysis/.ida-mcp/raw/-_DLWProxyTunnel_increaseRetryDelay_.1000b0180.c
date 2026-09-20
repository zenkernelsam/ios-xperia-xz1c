// -[DLWProxyTunnel increaseRetryDelay] @ 0x1000b0180 size=0x64
void __cdecl -[DLWProxyTunnel increaseRetryDelay](DLWProxyTunnel *self, SEL a2)
{
  double v3; // d0
  double v4; // d1
  double v5; // d0
  double v6; // d0
  double v7; // d1
  double v8; // d0
  bool v9; // nf

  -[DLWProxyTunnel retryDelay](self, "retryDelay");
  v4 = v3;
  v5 = 1.0;
  if ( v4 > 0.0 )
  {
    -[DLWProxyTunnel retryDelay](self, "retryDelay", 1.0);
    v7 = v6;
    v5 = 2.0;
    if ( v7 >= 2.0 )
    {
      -[DLWProxyTunnel retryDelay](self, "retryDelay");
      v9 = v8 < 5.0;
      v5 = 30.0;
      if ( v9 )
        v5 = 5.0;
    }
  }
  -[DLWProxyTunnel setRetryDelay:](self, "setRetryDelay:", v5);
}