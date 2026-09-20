// -[DLWMasqueSocket cleanupWithState:] @ 0x100030610
void __cdecl -[DLWMasqueSocket cleanupWithState:](DLWMasqueSocket *self, SEL a2, signed __int64 a3)
{
  void *v5; // x0
  masque_session *session; // x20
  __int64 v7; // x0
  DLWRelaySocket *relaySocket; // x0
  DLWRelaySocket *v9; // x0

  if ( (id)-[DLWMasqueSocket sessionState](self, "sessionState") != (id)4 )
  {
    -[DLWMasqueSocket setSessionState:](self, "setSessionState:", a3);
    v5 = -[DLWMasqueSocket cancelTickTimer](self, "cancelTickTimer");
    session = self->_session;
    if ( session )
    {
      v7 = masque_now_ns(v5);
      masque_session_close((__int64)session, 0, v7);
      masque_session_free((void **)self->_session);
      self->_session = 0;
    }
    relaySocket = self->_relaySocket;
    if ( relaySocket )
    {
      -[DLWRelaySocket setDelegate:](relaySocket, "setDelegate:", 0);
      -[DLWRelaySocket close](self->_relaySocket, "close");
      v9 = self->_relaySocket;
      self->_relaySocket = 0;
      objc_release(v9);
    }
  }
}
