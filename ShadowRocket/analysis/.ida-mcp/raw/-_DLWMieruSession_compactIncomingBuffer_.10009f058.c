// -[DLWMieruSession compactIncomingBuffer] @ 0x10009f058 size=0x114
void __cdecl -[DLWMieruSession compactIncomingBuffer](DLWMieruSession *self, SEL a2)
{
  NSMutableData *v3; // x20
  void *v4; // x21
  unsigned __int64 v5; // x22
  size_t v6; // x20
  NSMutableData *v7; // x21
  void *v8; // x22
  NSMutableData *v9; // x23
  NSMutableData *v10; // x21

  if ( -[DLWMieruSession incomingBufferOffset](self, "incomingBufferOffset") )
  {
    v3 = objc_retainAutoreleasedReturnValue(-[DLWMieruSession incomingBuffer](self, "incomingBuffer"));
    v4 = -[NSMutableData length](v3, "length");
    v5 = -[DLWMieruSession incomingBufferOffset](self, "incomingBufferOffset");
    objc_release(v3);
    v6 = (size_t)v4 - v5;
    if ( v4 != (void *)v5 )
    {
      v7 = objc_retainAutoreleasedReturnValue(-[DLWMieruSession incomingBuffer](self, "incomingBuffer"));
      v8 = -[NSMutableData mutableBytes](objc_retainAutorelease(v7), "mutableBytes");
      v9 = objc_retainAutoreleasedReturnValue(-[DLWMieruSession incomingBuffer](self, "incomingBuffer"));
      memmove(
        v8,
        (char *)-[DLWMieruSession incomingBufferOffset](self, "incomingBufferOffset")
      + (_QWORD)-[NSMutableData mutableBytes](objc_retainAutorelease(v9), "mutableBytes"),
        v6);
      objc_release(v9);
      objc_release(v7);
    }
    v10 = objc_retainAutoreleasedReturnValue(-[DLWMieruSession incomingBuffer](self, "incomingBuffer"));
    -[NSMutableData setLength:](v10, "setLength:", v6);
    objc_release(v10);
    -[DLWMieruSession setIncomingBufferOffset:](self, "setIncomingBufferOffset:", 0);
  }
}