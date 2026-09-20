// -[DLWMuxSocket preConnectWithInterface:error:] @ 0x10004d728
bool __cdecl -[DLWMuxSocket preConnectWithInterface:error:](DLWMuxSocket *self, SEL a2, unsigned int a3, id *a4)
{
  id WeakRetained; // x21
  const __CFString *v8; // x2
  id v9; // x20
  id v10; // x0

  WeakRetained = objc_loadWeakRetained((id *)&self->delegate);
  objc_release(WeakRetained);
  if ( !WeakRetained )
  {
    if ( !a4 )
      return 0;
    v8 = CFSTR("Attempting to connect without a delegate. Set a delegate first.");
LABEL_11:
    v9 = objc_retainAutoreleasedReturnValue(-[DLWMuxSocket badConfigError:](self, "badConfigError:", v8));
    v10 = objc_autorelease(v9);
    *a4 = v9;
    return 0;
  }
  if ( !self->delegateQueue )
  {
    if ( !a4 )
      return 0;
    v8 = CFSTR("Attempting to connect without a delegate queue. Set a delegate queue first.");
    goto LABEL_11;
  }
  if ( -[DLWMuxSocket isDisconnected](self, "isDisconnected") )
  {
    -[NSMutableArray removeAllObjects](self->readQueue, "removeAllObjects");
    -[NSMutableArray removeAllObjects](self->writeQueue, "removeAllObjects");
    return 1;
  }
  if ( a4 )
  {
    v8 = CFSTR("Attempting to connect while connected or accepting connections. Disconnect first.");
    goto LABEL_11;
  }
  return 0;
}
