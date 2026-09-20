// -[DLWQuicSocket preConnectWithInterface:error:] @ 0x10003f420
bool __cdecl -[DLWQuicSocket preConnectWithInterface:error:](DLWQuicSocket *self, SEL a2, unsigned int a3, id *a4)
{
  id WeakRetained; // x22
  const __CFString *v8; // x2
  id v9; // x20
  id v10; // x0

  WeakRetained = objc_loadWeakRetained((id *)&self->delegate);
  objc_release(WeakRetained);
  if ( !WeakRetained )
  {
    if ( a4 )
    {
      v8 = CFSTR("Attempting to connect without a delegate. Set a delegate first.");
      goto LABEL_13;
    }
    return 0;
  }
  if ( !self->delegateQueue )
  {
    if ( a4 )
    {
      v8 = CFSTR("Attempting to connect without a delegate queue. Set a delegate queue first.");
      goto LABEL_13;
    }
    return 0;
  }
  if ( !-[DLWQuicSocket isDisconnected](self, "isDisconnected") )
  {
    if ( a4 )
    {
      v8 = CFSTR("Attempting to connect while connected or accepting connections. Disconnect first.");
      goto LABEL_13;
    }
    return 0;
  }
  if ( (~self->config & 3) == 0 )
  {
    if ( a4 )
    {
      v8 = CFSTR("Both IPv4 and IPv6 have been disabled. Must enable at least one protocol first.");
LABEL_13:
      v9 = objc_retainAutoreleasedReturnValue(-[DLWQuicSocket badConfigError:](self, "badConfigError:", v8));
      v10 = objc_autorelease(v9);
      *a4 = v9;
      return 0;
    }
    return 0;
  }
  self->stateIndex = a3;
  -[NSMutableArray removeAllObjects](self->readQueue, "removeAllObjects");
  -[NSMutableArray removeAllObjects](self->writeQueue, "removeAllObjects");
  return 1;
}
