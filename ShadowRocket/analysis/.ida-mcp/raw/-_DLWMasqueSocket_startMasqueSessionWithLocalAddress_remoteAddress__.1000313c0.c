// -[DLWMasqueSocket startMasqueSessionWithLocalAddress:remoteAddress:] @ 0x1000313c0 size=0x154
void __cdecl -[DLWMasqueSocket startMasqueSessionWithLocalAddress:remoteAddress:](
        DLWMasqueSocket *self,
        SEL a2,
        id a3,
        id a4)
{
  id v6; // x19
  id v7; // x20
  masque_session *session; // x22
  int v9; // w23
  void *v10; // x24
  __int64 v11; // x0
  NSString *v13; // x22

  v6 = objc_retain(a3);
  v7 = objc_retain(a4);
  if ( self->_session && objc_msgSend(v6, "length") && objc_msgSend(v7, "length") )
  {
    session = self->_session;
    v9 = (unsigned int)objc_msgSend(objc_retainAutorelease(v6), "bytes");
    v10 = objc_msgSend(v6, "length");
    objc_msgSend(objc_retainAutorelease(v7), "bytes");
    objc_msgSend(v7, "length");
    masque_now_ns();
    v11 = masque_session_start((int)session, v9, (size_t)v10);
    if ( (_DWORD)v11 == -9 || (_DWORD)v11 == 0 )
    {
      -[DLWMasqueSocket driveSessionOnQueue](self, "driveSessionOnQueue");
    }
    else
    {
      v13 = objc_retainAutoreleasedReturnValue(
              +[NSString stringWithFormat:](
                &OBJC_CLASS___NSString,
                "stringWithFormat:",
                CFSTR("start failed => %s"),
                masque_result_string(v11)));
      -[DLWMasqueSocket closeWithReason:](self, "closeWithReason:", v13);
      objc_release(v13);
    }
  }
  else
  {
    -[DLWMasqueSocket closeWithReason:](self, "closeWithReason:", CFSTR("invalid udp address"));
  }
  objc_release(v7);
  objc_release(v6);
}