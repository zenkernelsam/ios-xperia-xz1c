// -[DLWMieruSession prepareIncomingBufferForAppendingLength:] @ 0x10009f16c size=0x94
void __cdecl -[DLWMieruSession prepareIncomingBufferForAppendingLength:](
        DLWMieruSession *self,
        SEL a2,
        unsigned __int64 a3)
{
  NSMutableData *v5; // x22
  NSUInteger v6; // x21

  if ( a3 )
  {
    if ( -[DLWMieruSession validateIncomingBufferState](self, "validateIncomingBufferState") )
    {
      if ( -[DLWMieruSession incomingBufferOffset](self, "incomingBufferOffset") )
      {
        v5 = objc_retainAutoreleasedReturnValue(-[DLWMieruSession incomingBuffer](self, "incomingBuffer"));
        v6 = -[NSMutableData length](v5, "length");
        objc_release(v5);
        if ( -[DLWMieruSession incomingBufferOffset](self, "incomingBufferOffset") >> 15 || v6 + a3 >= 0x8000 )
          -[DLWMieruSession compactIncomingBuffer](self, "compactIncomingBuffer");
      }
    }
  }
}