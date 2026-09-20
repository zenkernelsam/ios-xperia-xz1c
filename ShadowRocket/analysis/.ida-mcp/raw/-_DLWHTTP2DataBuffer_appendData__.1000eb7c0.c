// -[DLWHTTP2DataBuffer appendData:] @ 0x1000eb7c0
void __cdecl -[DLWHTTP2DataBuffer appendData:](DLWHTTP2DataBuffer *self, SEL a2, id a3)
{
  id v4; // x19

  v4 = objc_retain(a3);
  if ( objc_msgSend(v4, "length") )
    -[NSMutableArray addObject:](self->_chunks, "addObject:", v4);
  objc_release(v4);
}
