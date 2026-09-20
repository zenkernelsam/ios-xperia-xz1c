// -[DLWWireguardSocket closeSocket] @ 0x10002d924
void __cdecl -[DLWWireguardSocket closeSocket](DLWWireguardSocket *self, SEL a2)
{
  DLWRelaySocket *v3; // x20
  DLWRelaySocket *v4; // x20
  DLWRelaySocket *v5; // x20

  v3 = objc_retainAutoreleasedReturnValue(-[DLWWireguardSocket socket](self, "socket"));
  objc_release(v3);
  if ( v3 )
  {
    v4 = objc_retainAutoreleasedReturnValue(-[DLWWireguardSocket socket](self, "socket"));
    -[DLWRelaySocket setDelegate:](v4, "setDelegate:", 0);
    objc_release(v4);
    v5 = objc_retainAutoreleasedReturnValue(-[DLWWireguardSocket socket](self, "socket"));
    -[DLWRelaySocket close](v5, "close");
    objc_release(v5);
    -[DLWWireguardSocket setSocket:](self, "setSocket:", 0);
  }
  self->flags &= ~8u;
}
