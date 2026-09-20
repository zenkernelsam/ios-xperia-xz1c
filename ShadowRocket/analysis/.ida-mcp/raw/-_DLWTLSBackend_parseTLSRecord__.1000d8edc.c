// -[DLWTLSBackend parseTLSRecord:] @ 0x1000d8edc size=0x130
bool __cdecl -[DLWTLSBackend parseTLSRecord:](DLWTLSBackend *self, SEL a2, id a3)
{
  id v4; // x19
  unsigned __int8 *v5; // x21
  __int64 v6; // x0
  char v7; // w22
  unsigned __int8 *v8; // x8
  unsigned int readState; // w13
  signed __int64 v10; // x13
  unsigned __int64 v11; // x15
  int v12; // w13
  __int16 v13; // t1
  int v14; // t1
  int recordRemaining; // w15
  bool v16; // w13
  unsigned __int8 v17; // w14

  v4 = objc_retain(a3);
  v5 = (unsigned __int8 *)objc_msgSend(objc_retainAutorelease(v4), "bytes");
  v6 = (__int64)objc_msgSend(v4, "length");
  if ( v6 < 1 )
  {
    v7 = 0;
  }
  else
  {
    v7 = 0;
    v8 = &v5[v6];
    do
    {
      readState = self->_readState;
      if ( readState > 2 )
      {
        switch ( readState )
        {
          case 3u:
            v13 = *v5++;
            self->_recordRemaining = v13 << 8;
            self->_readState = 4;
            break;
          case 4u:
            v14 = *v5++;
            recordRemaining = self->_recordRemaining;
            self->_recordRemaining = recordRemaining | v14;
            v16 = (recordRemaining | v14) == 0;
            if ( recordRemaining | v14 )
              v17 = 5;
            else
              v17 = 0;
            v7 |= v16;
            self->_readState = v17;
            break;
          case 5u:
            v10 = v8 - v5;
            v11 = self->_recordRemaining;
            if ( v8 - v5 >= v11 )
              v10 = self->_recordRemaining;
            v5 += v10;
            v12 = v11 - v10;
            self->_recordRemaining = v12;
            if ( !v12 )
            {
              self->_readState = 0;
              v7 = 1;
            }
            break;
        }
      }
      else if ( readState < 3 )
      {
        self->_readState = readState + 1;
        ++v5;
      }
    }
    while ( v5 < v8 );
  }
  objc_release(v4);
  return v7 & 1;
}