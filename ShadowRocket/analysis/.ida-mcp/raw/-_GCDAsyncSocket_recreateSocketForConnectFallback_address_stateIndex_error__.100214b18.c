// -[GCDAsyncSocket recreateSocketForConnectFallback:address:stateIndex:error:] @ 0x100214b18
// local variable allocation has failed, the output may be wrong!
int __cdecl -[GCDAsyncSocket recreateSocketForConnectFallback:address:stateIndex:error:](
        GCDAsyncSocket *self,
        SEL a2,
        int a3,
        id a4,
        int a5,
        int *a6)
{
  __int64 v8; // x22
  id v10; // x19
  int v11; // w22
  _BYTE *v12; // x24
  __int64 v13; // x2
  __int64 interfaceIndex; // x3
  id v15; // x0
  void *v16; // x23
  unsigned int v17; // w0
  id v19; // [xsp+8h] [xbp-38h] BYREF

  v8 = *(_QWORD *)&a3;
  v10 = objc_retain(a4);
  if ( self->stateIndex == a5 && !-[GCDAsyncSocket isConnected](self, "isConnected") )
  {
    v12 = objc_msgSend(objc_retainAutorelease(v10), "bytes");
    -[GCDAsyncSocket closeSocket:](self, "closeSocket:", v8);
    v13 = (unsigned __int8)v12[1];
    interfaceIndex = self->interfaceIndex;
    v19 = 0;
    v11 = -[GCDAsyncSocket createSocket:connectInterface:errPtr:](
            self,
            "createSocket:connectInterface:errPtr:",
            v13,
            interfaceIndex,
            &v19);
    v15 = objc_retain(v19);
    v16 = v15;
    if ( v11 == -1 )
    {
      if ( a6 )
      {
        if ( v15 )
          v17 = (unsigned int)objc_msgSend(v15, "code");
        else
          v17 = *__error();
        *a6 = v17;
      }
    }
    else if ( v12[1] == 2 )
    {
      self->socket4FD = v11;
    }
    else
    {
      self->socket6FD = v11;
    }
    objc_release(v16);
  }
  else
  {
    -[GCDAsyncSocket closeSocket:](self, "closeSocket:", v8);
    v11 = -1;
  }
  objc_release(v10);
  return v11;
}
