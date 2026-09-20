// -[GCDXTLSParser writePaddingBufferWithBytes:] @ 0x100234f58
signed __int64 __cdecl -[GCDXTLSParser writePaddingBufferWithBytes:](GCDXTLSParser *self, SEL a2, const char *a3)
{
  ssl_record_context_s *writer; // x23
  ssl_record_context_s *reader; // x24
  GCDAsyncSocketPreBuffer *v7; // x0
  GCDAsyncSocketPreBuffer *paddingBuffer; // x8
  char var6_high; // w8
  int v10; // w22
  __int64 v11; // x25
  unsigned __int64 v12; // x9
  __int64 v13; // x21
  int v14; // w8
  unsigned __int16 v16; // w0
  __int64 v17; // x21
  char *v18; // x0
  unsigned int v19; // w8
  unsigned int v20; // w9
  char var7_high; // w10
  unsigned int v22; // w8
  unsigned int v23; // w9
  char *v24; // x11
  char *v25; // x22

  reader = self->_reader;
  writer = self->_writer;
  if ( !self->_paddingBuffer )
  {
    v7 = -[GCDAsyncSocketPreBuffer init](objc_alloc(&OBJC_CLASS___GCDAsyncSocketPreBuffer), "init");
    paddingBuffer = self->_paddingBuffer;
    self->_paddingBuffer = v7;
    objc_release(paddingBuffer);
  }
  var6_high = HIBYTE(writer[1].var6);
  v10 = var6_high & 0xC;
  if ( (var6_high & 0xC) != 0 )
  {
    v11 = 0;
  }
  else
  {
    var6_high |= 4u;
    HIBYTE(writer[1].var6) = var6_high;
    v11 = 16;
  }
  v12 = *(unsigned __int16 *)&writer[2].var1;
  v13 = v12 + v11 + 5;
  v14 = var6_high & 3;
  if ( v12 <= 0x383 && v14 == 0 )
    v16 = arc4random_uniform(0x1F4u) - *(_WORD *)&writer[2].var1 + 900;
  else
    v16 = arc4random_uniform(0x100u);
  *(_WORD *)&writer[2].var3 = v16;
  v17 = v13 + v16;
  -[GCDAsyncSocketPreBuffer ensureCapacityForWrite:](self->_paddingBuffer, "ensureCapacityForWrite:", v17);
  v18 = -[GCDAsyncSocketPreBuffer writeBuffer](self->_paddingBuffer, "writeBuffer");
  v19 = bswap32(*(unsigned __int16 *)&writer[2].var1);
  v20 = bswap32(*(unsigned __int16 *)&writer[2].var3);
  if ( (*(&reader[2].var4 + 1) & 3) != 0 )
    var7_high = HIBYTE(reader[1].var7);
  else
    var7_high = (reader[1].var6 & 0x300) != 0 || (writer[1].var6 & 0x300) != 0;
  v22 = HIWORD(v19);
  v23 = HIWORD(v20);
  HIBYTE(writer[1].var7) = var7_high;
  if ( !v10 )
    *(_OWORD *)v18 = *(_OWORD *)self->_uuidBytes;
  v24 = &v18[v11];
  *v24 = var7_high;
  *(_WORD *)(v24 + 1) = v22;
  *(_WORD *)(v24 + 3) = v23;
  v25 = &v18[v11 + 5];
  memcpy(v25, a3, *(unsigned __int16 *)&writer[2].var1);
  if ( *(_WORD *)&writer[2].var3 )
    arc4random_buf(&v25[*(unsigned __int16 *)&writer[2].var1], *(unsigned __int16 *)&writer[2].var3);
  -[GCDAsyncSocketPreBuffer didWrite:](self->_paddingBuffer, "didWrite:", v17);
  *(_DWORD *)&writer[2].var1 = 0;
  return -[GCDXTLSParser writePaddingData](self, "writePaddingData");
}
