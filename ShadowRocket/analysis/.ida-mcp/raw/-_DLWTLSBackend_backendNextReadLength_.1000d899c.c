// -[DLWTLSBackend backendNextReadLength] @ 0x1000d899c size=0x80
unsigned __int64 __cdecl -[DLWTLSBackend backendNextReadLength](DLWTLSBackend *self, SEL a2)
{
  int readState; // w9
  unsigned __int64 result; // x0
  unsigned int recordRemaining; // w8

  readState = self->_readState;
  result = 5;
  if ( readState <= 2 )
  {
    if ( readState == 1 )
    {
      return 4;
    }
    else if ( readState == 2 )
    {
      return 3;
    }
  }
  else
  {
    switch ( readState )
    {
      case 3:
        return 2;
      case 4:
        return 1;
      case 5:
        recordRemaining = self->_recordRemaining;
        if ( recordRemaining >= 0x1000 )
          return 4096;
        else
          return recordRemaining;
    }
  }
  return result;
}