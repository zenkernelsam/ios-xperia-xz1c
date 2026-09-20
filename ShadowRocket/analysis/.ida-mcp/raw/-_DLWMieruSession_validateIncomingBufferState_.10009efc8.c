// -[DLWMieruSession validateIncomingBufferState] @ 0x10009efc8 size=0x90
bool __cdecl -[DLWMieruSession validateIncomingBufferState](DLWMieruSession *self, SEL a2)
{
  unsigned __int64 v3; // x20
  NSMutableData *v4; // x22
  NSUInteger v5; // x21
  NSMutableData *v6; // x22

  v3 = -[DLWMieruSession incomingBufferOffset](self, "incomingBufferOffset");
  v4 = objc_retainAutoreleasedReturnValue(-[DLWMieruSession incomingBuffer](self, "incomingBuffer"));
  v5 = -[NSMutableData length](v4, "length");
  objc_release(v4);
  if ( v3 > v5 )
  {
    v6 = objc_retainAutoreleasedReturnValue(-[DLWMieruSession incomingBuffer](self, "incomingBuffer"));
    -[NSMutableData setLength:](v6, "setLength:", 0);
    objc_release(v6);
    -[DLWMieruSession setIncomingBufferOffset:](self, "setIncomingBufferOffset:", 0);
  }
  return v3 <= v5;
}