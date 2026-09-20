// -[DLWProxyTunnel bindListeners] @ 0x1000b0e94 size=0x44
void __cdecl -[DLWProxyTunnel bindListeners](DLWProxyTunnel *self, SEL a2)
{
  if ( -[DLWProxyTunnel bindSockets](self, "bindSockets") )
  {
    -[DLWProxyTunnel resetRetryDelay](self, "resetRetryDelay");
  }
  else
  {
    -[DLWProxyTunnel setRetryDelay:](self, "setRetryDelay:", 1.0);
    -[DLWProxyTunnel scheduleRetryTimer](self, "scheduleRetryTimer");
  }
}