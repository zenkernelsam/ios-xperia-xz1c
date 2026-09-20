// -[DLWTailscaleSocket updateExitNodeRoutingReady] @ 0x10012f284
void __cdecl -[DLWTailscaleSocket updateExitNodeRoutingReady](DLWTailscaleSocket *self, SEL a2)
{
  tailscale_client *tc; // x0
  __int64 exit_node_peer; // x0
  char v5; // w8

  tc = self->_tc;
  if ( tc && (exit_node_peer = tailscale_client_get_exit_node_peer(tc)) != 0 )
  {
    if ( (*(_BYTE *)(exit_node_peer + 969) & 1) != 0 )
      v5 = 1;
    else
      v5 = *(_BYTE *)(exit_node_peer + 970);
  }
  else
  {
    v5 = 0;
  }
  atomic_store(v5 & 1, (unsigned __int8 *)&self->_exitNodeRoutingReady);
}
