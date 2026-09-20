// -[DLWMieruSession consumeIncomingLength:] @ 0x10009f200 size=0x12c
void __cdecl -[DLWMieruSession consumeIncomingLength:](DLWMieruSession *self, SEL a2, unsigned __int64 a3)
{
  NSMutableData *v5; // x21
  unsigned __int64 v6; // x20
  NSMutableData *v7; // x21
  NSUInteger v8; // x22
  unsigned __int64 v9; // x20
  NSMutableData *v10; // x21
  NSUInteger v11; // x22
  NSMutableData *v12; // x20

  v5 = objc_retainAutoreleasedReturnValue(-[DLWMieruSession incomingBuffer](self, "incomingBuffer"));
  -[NSMutableData length](v5, "length");
  -[DLWMieruSession incomingBufferOffset](self, "incomingBufferOffset");
  objc_release(v5);
  -[DLWMieruSession setIncomingBufferOffset:](
    self,
    "setIncomingBufferOffset:",
    (char *)-[DLWMieruSession incomingBufferOffset](self, "incomingBufferOffset") + a3);
  v6 = -[DLWMieruSession incomingBufferOffset](self, "incomingBufferOffset");
  v7 = objc_retainAutoreleasedReturnValue(-[DLWMieruSession incomingBuffer](self, "incomingBuffer"));
  v8 = -[NSMutableData length](v7, "length");
  objc_release(v7);
  if ( v6 >= v8 )
  {
    v12 = objc_retainAutoreleasedReturnValue(-[DLWMieruSession incomingBuffer](self, "incomingBuffer"));
    -[NSMutableData setLength:](v12, "setLength:", 0);
    objc_release(v12);
    -[DLWMieruSession setIncomingBufferOffset:](self, "setIncomingBufferOffset:", 0);
  }
  else if ( -[DLWMieruSession incomingBufferOffset](self, "incomingBufferOffset") >> 15
         || (v9 = -[DLWMieruSession incomingBufferOffset](self, "incomingBufferOffset"),
             v10 = objc_retainAutoreleasedReturnValue(-[DLWMieruSession incomingBuffer](self, "incomingBuffer")),
             v11 = -[NSMutableData length](v10, "length"),
             objc_release(v10),
             v9 >= v11 >> 1) )
  {
    -[DLWMieruSession compactIncomingBuffer](self, "compactIncomingBuffer");
  }
}