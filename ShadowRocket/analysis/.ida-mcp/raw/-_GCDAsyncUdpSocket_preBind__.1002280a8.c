// -[GCDAsyncUdpSocket preBind:] @ 0x1002280a8
bool __cdecl -[GCDAsyncUdpSocket preBind:](GCDAsyncUdpSocket *self, SEL a2, id *a3)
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
      if ( a3 )
      {
        v7 = CFSTR("Cannot bind a socket more than once.");
        goto LABEL_8;
      }
    }
    else if ( (flags & 0xC) != 0 )
    {
      if ( a3 )
      {
        v7 = CFSTR("Cannot bind after connecting. If needed, bind first, then connect.");
LABEL_8:
        v8 = objc_retainAutoreleasedReturnValue(-[GCDAsyncUdpSocket badConfigError:](self, "badConfigError:", v7));
        v5 = objc_autorelease(v8);
        *a3 = v8;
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
        v7 = CFSTR("Both IPv4 and IPv6 have been disabled. Must enable at least one protocol first.");
        goto LABEL_8;
      }
    }
    LOBYTE(v5) = 0;
  }
  return (char)v5;
}
