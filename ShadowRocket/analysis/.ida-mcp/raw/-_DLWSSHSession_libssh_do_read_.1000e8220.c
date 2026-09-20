// -[DLWSSHSession libssh_do_read] @ 0x1000e8220 size=0xf4
void __cdecl -[DLWSSHSession libssh_do_read](DLWSSHSession *self, SEL a2)
{
  ssh_session_st *session; // x0
  int v4; // w0
  ssh_session_st *v5; // x0
  unsigned int flags; // w9

  while ( 1 )
  {
    session = self->session;
    if ( !session )
      break;
    v4 = ssh_session_process(session, a2);
    if ( v4 == -2 )
      goto LABEL_8;
    if ( v4 < 0 )
    {
      -[DLWSSHSession closeWithReason:](self, "closeWithReason:", CFSTR("transport read error"));
LABEL_8:
      if ( self->session )
      {
        if ( !-[DLWSSHSession bytesAvailable](self, "bytesAvailable") && (self->flags & 0x800) == 0 )
          -[DLWSSHSession resumeReadSource](self, "resumeReadSource");
        v5 = self->session;
        if ( v5 )
        {
          if ( (unsigned int)ssh_session_wants_write(v5) )
            -[DLWSSHSession resumeWriteSource](self, "resumeWriteSource");
          if ( self->session && self->currentWrite )
          {
            flags = self->flags;
            if ( (flags & 0x400) == 0 )
            {
              self->flags = flags | 0x400;
              -[DLWSSHSession doWriteData](self, "doWriteData");
            }
          }
        }
      }
      return;
    }
    if ( !v4 || (self->flags & 0x800) != 0 )
      goto LABEL_8;
  }
}