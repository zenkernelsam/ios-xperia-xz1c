// -[DLWMasqueSocket relaySocket:didReceiveData:] @ 0x100032160
void __cdecl -[DLWMasqueSocket relaySocket:didReceiveData:](DLWMasqueSocket *self, SEL a2, id a3, id a4)
{
  DLWRelaySocket *v6; // x19
  id v7; // x20
  masque_session *session; // x22
  void *v9; // x23
  void *v10; // x24
  __int64 v11; // x0
  NSString *v13; // x22

  v6 = (DLWRelaySocket *)objc_retain(a3);
  v7 = objc_retain(a4);
  if ( self->_relaySocket == v6
    && self->_session
    && (id)-[DLWMasqueSocket sessionState](self, "sessionState") != (id)3
    && (id)-[DLWMasqueSocket sessionState](self, "sessionState") != (id)4 )
  {
    session = self->_session;
    v9 = objc_msgSend(objc_retainAutorelease(v7), "bytes");
    v10 = objc_msgSend(v7, "length");
    masque_now_ns(v10);
    v11 = masque_session_recv_packet(session, (__int64)v9, (__int64)v10);
    if ( (_DWORD)v11 == -9 || (_DWORD)v11 == 0 )
    {
      if ( (unsigned int)masque_session_state((__int64)self->_session) - 7 > 1 )
        -[DLWMasqueSocket scheduleNextTickOnQueue](self, "scheduleNextTickOnQueue");
      else
        -[DLWMasqueSocket closeWithReason:](self, "closeWithReason:", CFSTR("session closed"));
    }
    else
    {
      v13 = objc_retainAutoreleasedReturnValue(
              +[NSString stringWithFormat:](
                &OBJC_CLASS___NSString,
                "stringWithFormat:",
                CFSTR("recv failed => %s"),
                masque_result_string(v11)));
      -[DLWMasqueSocket closeWithReason:](self, "closeWithReason:", v13);
      objc_release(v13);
    }
  }
  objc_release(v7);
  objc_release(v6);
}
