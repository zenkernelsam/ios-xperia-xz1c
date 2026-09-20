// -[DLWStreamRelaySocket markHandshakeCompleteWithAddress:] @ 0x1000fad14
void __cdecl -[DLWStreamRelaySocket markHandshakeCompleteWithAddress:](DLWStreamRelaySocket *self, SEL a2, id a3)
{
  id v4; // x20
  DLWServer *v5; // x21
  DLWBackend *v6; // x21

  v4 = objc_retain(a3);
  if ( !-[DLWStreamRelaySocket handshaked](self, "handshaked") )
  {
    -[DLWStreamRelaySocket setHandshaked:](self, "setHandshaked:", 1);
    v5 = objc_retainAutoreleasedReturnValue(-[DLWRelaySocket server](self, "server"));
    -[DLWServer setFails:](v5, "setFails:", 0);
    objc_release(v5);
    v6 = objc_retainAutoreleasedReturnValue(-[DLWStreamRelaySocket backend](self, "backend"));
    -[DLWBackend success](v6, "success");
    objc_release(v6);
    -[DLWRelaySocket notifyDelegateDidConnectToAddress:](self, "notifyDelegateDidConnectToAddress:", v4);
    -[DLWStreamRelaySocket sendPendingWrites](self, "sendPendingWrites");
  }
  objc_release(v4);
}
