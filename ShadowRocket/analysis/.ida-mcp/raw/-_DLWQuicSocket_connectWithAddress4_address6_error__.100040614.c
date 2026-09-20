// -[DLWQuicSocket connectWithAddress4:address6:error:] @ 0x100040614
bool __cdecl -[DLWQuicSocket connectWithAddress4:address6:error:](DLWQuicSocket *self, SEL a2, id a3, id a4, id *a5)
{
  id v8; // x19
  id v9; // x20
  unsigned __int16 config; // w24
  int socket4FD; // w8
  __int64 socket6FD; // x22
  void *v13; // x0
  void *v14; // x23
  id v15; // x24
  id v16; // x23
  bool v17; // w21

  v8 = objc_retain(a3);
  v9 = objc_retain(a4);
  config = self->config;
  if ( v8 )
    self->socket4FD = -[DLWQuicSocket createSocket:connectInterface:errPtr:](
                        self,
                        "createSocket:connectInterface:errPtr:",
                        2,
                        self->interfaceIndex,
                        a5);
  if ( v9 )
    self->socket6FD = -[DLWQuicSocket createSocket:connectInterface:errPtr:](
                        self,
                        "createSocket:connectInterface:errPtr:",
                        30,
                        self->interfaceIndex,
                        a5);
  socket4FD = self->socket4FD;
  if ( socket4FD != -1 )
  {
    if ( (config & 4) == 0 )
    {
LABEL_12:
      v13 = v8;
      v14 = v9;
      socket6FD = (unsigned int)self->socket4FD;
      goto LABEL_13;
    }
LABEL_10:
    socket6FD = (unsigned int)self->socket6FD;
    v13 = v9;
    v14 = v8;
    if ( socket4FD == -1 || (_DWORD)socket6FD != -1 )
      goto LABEL_13;
    goto LABEL_12;
  }
  socket6FD = (unsigned int)self->socket6FD;
  if ( (_DWORD)socket6FD == -1 )
  {
    v17 = 0;
    goto LABEL_14;
  }
  v13 = v9;
  v14 = v8;
  if ( (config & 4) != 0 )
    goto LABEL_10;
LABEL_13:
  v15 = objc_retain(v13);
  v16 = objc_retain(v14);
  -[DLWQuicSocket connectSocket:address:stateIndex:](
    self,
    "connectSocket:address:stateIndex:",
    socket6FD,
    v15,
    (unsigned int)self->stateIndex);
  objc_release(v16);
  objc_release(v15);
  v17 = 1;
LABEL_14:
  objc_release(v9);
  objc_release(v8);
  return v17;
}
