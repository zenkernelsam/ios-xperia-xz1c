// -[DLWMasqueSocket driveSessionOnQueue] @ 0x100031804 size=0xe4
void __cdecl -[DLWMasqueSocket driveSessionOnQueue](DLWMasqueSocket *self, SEL a2)
{
  masque_session *session; // x20
  __int64 v4; // x0
  __int64 v5; // x0
  __int64 v6; // x0
  NSString *v7; // x20

  if ( self->_session
    && (void *)-[DLWMasqueSocket sessionState](self, "sessionState") != (void *)3
    && (void *)-[DLWMasqueSocket sessionState](self, "sessionState") != (void *)4 )
  {
    session = self->_session;
    v4 = masque_now_ns();
    v5 = masque_session_tick(session, v4);
    if ( v5 < 0 )
    {
      v6 = masque_session_error(self->_session);
      v7 = objc_retainAutoreleasedReturnValue(
             +[NSString stringWithFormat:](
               &OBJC_CLASS___NSString,
               "stringWithFormat:",
               CFSTR("tick failed => %s"),
               masque_result_string(v6)));
      -[DLWMasqueSocket closeWithReason:](self, "closeWithReason:", v7);
      objc_release(v7);
    }
    else
    {
      -[DLWMasqueSocket scheduleTickTimerWithDelay:](self, "scheduleTickTimerWithDelay:", v5);
    }
  }
}