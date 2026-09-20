// -[DLWTailscaleSocket loadPersistentKeys] @ 0x10012e9d4
bool __cdecl -[DLWTailscaleSocket loadPersistentKeys](DLWTailscaleSocket *self, SEL a2)
{
  bool v3; // w21
  id v4; // x21
  NSData *v5; // x19
  void *v6; // x0
  _OWORD *v7; // x0
  __int128 v8; // q1
  __int128 v9; // q1
  __int128 v10; // q0
  __int128 v11; // q0

  if ( -[DLWTailscaleSocket resetPersistentKeysIfRequested](self, "resetPersistentKeysIfRequested") )
    return 0;
  v4 = objc_retainAutoreleasedReturnValue(-[DLWTailscaleSocket persistentKeysURL](self, "persistentKeysURL"));
  v5 = objc_retainAutoreleasedReturnValue(+[NSData dataWithContentsOfURL:](&OBJC_CLASS___NSData, "dataWithContentsOfURL:", v4));
  objc_release(v4);
  v6 = -[NSData length](v5, "length");
  v3 = v6 == (void *)128;
  if ( v6 == (void *)128 )
  {
    v7 = -[NSData bytes](objc_retainAutorelease(v5), "bytes");
    v8 = v7[1];
    *(_OWORD *)self->_keys.machine_private = *v7;
    *(_OWORD *)&self->_keys.machine_private[16] = v8;
    v9 = v7[3];
    *(_OWORD *)self->_keys.machine_public = v7[2];
    *(_OWORD *)&self->_keys.machine_public[16] = v9;
    v10 = v7[5];
    *(_OWORD *)self->_keys.node_private = v7[4];
    *(_OWORD *)&self->_keys.node_private[16] = v10;
    v11 = v7[7];
    *(_OWORD *)self->_keys.node_public = v7[6];
    *(_OWORD *)&self->_keys.node_public[16] = v11;
  }
  objc_release(v5);
  return v3;
}
