// -[DLWMasqueSocket scheduleNextTickOnQueue] @ 0x1000318e8
void __cdecl -[DLWMasqueSocket scheduleNextTickOnQueue](DLWMasqueSocket *self, SEL a2)
{
  signed __int64 v3; // x0
  masque_session *session; // x20
  __int64 timeout; // x0

  if ( self->_session )
  {
    if ( (id)-[DLWMasqueSocket sessionState](self, "sessionState") != (id)3 )
    {
      v3 = -[DLWMasqueSocket sessionState](self, "sessionState");
      if ( v3 != 4 )
      {
        session = self->_session;
        masque_now_ns(v3);
        timeout = masque_session_next_timeout(session);
        if ( (timeout & 0x8000000000000000LL) == 0 )
          -[DLWMasqueSocket scheduleTickTimerWithDelay:](self, "scheduleTickTimerWithDelay:", timeout);
      }
    }
  }
}
