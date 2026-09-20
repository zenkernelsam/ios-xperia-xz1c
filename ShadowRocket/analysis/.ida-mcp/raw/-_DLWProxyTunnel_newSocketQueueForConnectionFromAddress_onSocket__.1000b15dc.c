// -[DLWProxyTunnel newSocketQueueForConnectionFromAddress:onSocket:] @ 0x1000b15dc size=0x1c
id __cdecl -[DLWProxyTunnel newSocketQueueForConnectionFromAddress:onSocket:](
        DLWProxyTunnel *self,
        SEL a2,
        id a3,
        id a4)
{
  return objc_retainAutoreleasedReturnValue(-[DLWProxyTunnel queue](self, "queue", a3, a4));
}