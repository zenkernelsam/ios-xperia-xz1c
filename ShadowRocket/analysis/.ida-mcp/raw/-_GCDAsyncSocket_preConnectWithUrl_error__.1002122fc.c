// -[GCDAsyncSocket preConnectWithUrl:error:] @ 0x1002122fc
bool __cdecl -[GCDAsyncSocket preConnectWithUrl:error:](GCDAsyncSocket *self, SEL a2, id a3, id *a4)
{
  id v6; // x19
  id WeakRetained; // x22
  id v8; // x23
  bool v9; // w22
  const __CFString *v10; // x2

  v6 = objc_retain(a3);
  WeakRetained = objc_loadWeakRetained((id *)&self->delegate);
  objc_release(WeakRetained);
  if ( !WeakRetained )
  {
    if ( !a4 )
      goto LABEL_13;
    v10 = CFSTR("Attempting to connect without a delegate. Set a delegate first.");
LABEL_12:
    v9 = 0;
    *a4 = objc_autorelease(objc_retainAutoreleasedReturnValue(-[GCDAsyncSocket badConfigError:](self, "badConfigError:", v10)));
    goto LABEL_17;
  }
  if ( !self->delegateQueue )
  {
    if ( !a4 )
      goto LABEL_13;
    v10 = CFSTR("Attempting to connect without a delegate queue. Set a delegate queue first.");
    goto LABEL_12;
  }
  if ( !-[GCDAsyncSocket isDisconnected](self, "isDisconnected") )
  {
    if ( a4 )
    {
      v10 = CFSTR("Attempting to connect while connected or accepting connections. Disconnect first.");
      goto LABEL_12;
    }
LABEL_13:
    v9 = 0;
    goto LABEL_17;
  }
  v8 = objc_retainAutoreleasedReturnValue(-[GCDAsyncSocket getInterfaceAddressFromUrl:](self, "getInterfaceAddressFromUrl:", v6));
  v9 = v8 != 0;
  if ( v8 )
  {
    objc_storeStrong((id *)&self->connectInterfaceUN, v8);
    -[NSMutableArray removeAllObjects](self->readQueue, "removeAllObjects");
    -[NSMutableArray removeAllObjects](self->writeQueue, "removeAllObjects");
  }
  else if ( a4 )
  {
    *a4 = objc_autorelease(
            objc_retainAutoreleasedReturnValue(
              -[GCDAsyncSocket badParamError:](
                self,
                "badParamError:",
                CFSTR("Unknown interface. Specify valid interface by name (e.g. \"en1\") or IP address."))));
  }
  objc_release(v8);
LABEL_17:
  objc_release(v6);
  return v9;
}
