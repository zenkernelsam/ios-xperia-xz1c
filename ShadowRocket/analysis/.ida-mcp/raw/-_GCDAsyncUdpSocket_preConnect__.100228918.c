// -[GCDAsyncUdpSocket preConnect:] @ 0x100228918
bool __cdecl -[GCDAsyncUdpSocket preConnect:](GCDAsyncUdpSocket *self, SEL a2, id *a3)
{
  id v5; // x0
  const __CFString *v6; // x2
  id v7; // x20

  LODWORD(v5) = -[GCDAsyncUdpSocket preOp:](self, "preOp:");
  if ( (_DWORD)v5 )
  {
    if ( (self->flags & 0xC) != 0 )
    {
      if ( a3 )
      {
        v6 = CFSTR("Cannot connect a socket more than once.");
LABEL_8:
        v7 = objc_retainAutoreleasedReturnValue(-[GCDAsyncUdpSocket badConfigError:](self, "badConfigError:", v6));
        v5 = objc_autorelease(v7);
        *a3 = v7;
        LOBYTE(v5) = 0;
        return (char)v5;
      }
    }
    else
    {
      if ( (~self->config & 3) != 0 )
      {
        LOBYTE(v5) = 1;
        return (char)v5;
      }
      if ( a3 )
      {
        v6 = CFSTR("Both IPv4 and IPv6 have been disabled. Must enable at least one protocol first.");
        goto LABEL_8;
      }
    }
    LOBYTE(v5) = 0;
  }
  return (char)v5;
}
