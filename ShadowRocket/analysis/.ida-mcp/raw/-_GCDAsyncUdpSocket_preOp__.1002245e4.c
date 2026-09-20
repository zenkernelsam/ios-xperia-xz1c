// -[GCDAsyncUdpSocket preOp:] @ 0x1002245e4
bool __cdecl -[GCDAsyncUdpSocket preOp:](GCDAsyncUdpSocket *self, SEL a2, id *a3)
{
  id WeakRetained; // x21
  const __CFString *v7; // x2
  id v8; // x20
  id v9; // x0

  WeakRetained = objc_loadWeakRetained(&self->delegate);
  objc_release(WeakRetained);
  if ( WeakRetained )
  {
    if ( self->delegateQueue )
      return 1;
    if ( a3 )
    {
      v7 = CFSTR("Attempting to use socket without a delegate queue. Set a delegate queue first.");
      goto LABEL_8;
    }
  }
  else if ( a3 )
  {
    v7 = CFSTR("Attempting to use socket without a delegate. Set a delegate first.");
LABEL_8:
    v8 = objc_retainAutoreleasedReturnValue(-[GCDAsyncUdpSocket badConfigError:](self, "badConfigError:", v7));
    v9 = objc_autorelease(v8);
    *a3 = v8;
    return 0;
  }
  return 0;
}
