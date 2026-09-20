// -[GCDAsyncUdpSocket preJoin:] @ 0x100229364
bool __cdecl -[GCDAsyncUdpSocket preJoin:](GCDAsyncUdpSocket *self, SEL a2, id *a3)
{
  id v5; // x0
  unsigned int flags; // w8
  const __CFString *v7; // x2
  id v8; // x20

  LODWORD(v5) = -[GCDAsyncUdpSocket preOp:](self, "preOp:");
  if ( (_DWORD)v5 )
  {
    flags = self->flags;
    if ( (flags & 2) != 0 )
    {
      if ( (flags & 0xC) == 0 )
      {
        LOBYTE(v5) = 1;
        return (char)v5;
      }
      if ( a3 )
      {
        v7 = CFSTR("Cannot join a multicast group if connected.");
        goto LABEL_8;
      }
    }
    else if ( a3 )
    {
      v7 = CFSTR("Must bind a socket before joining a multicast group.");
LABEL_8:
      v8 = objc_retainAutoreleasedReturnValue(-[GCDAsyncUdpSocket badConfigError:](self, "badConfigError:", v7));
      v5 = objc_autorelease(v8);
      *a3 = v8;
      LOBYTE(v5) = 0;
      return (char)v5;
    }
    LOBYTE(v5) = 0;
  }
  return (char)v5;
}
