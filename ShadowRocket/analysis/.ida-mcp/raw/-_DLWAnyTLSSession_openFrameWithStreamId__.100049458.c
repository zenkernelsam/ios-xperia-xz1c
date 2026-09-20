// -[DLWAnyTLSSession openFrameWithStreamId:] @ 0x100049458 size=0xbc
void __cdecl -[DLWAnyTLSSession openFrameWithStreamId:](DLWAnyTLSSession *self, SEL a2, unsigned int a3)
{
  NSMutableData *v5; // x21
  __int16 v6; // [xsp+6h] [xbp-2Ah] BYREF
  unsigned int v7; // [xsp+8h] [xbp-28h] BYREF
  char v8; // [xsp+Fh] [xbp-21h] BYREF

  self->flags &= 0xFFFFFE7F;
  v5 = objc_retainAutoreleasedReturnValue(+[NSMutableData dataWithCapacity:](&OBJC_CLASS___NSMutableData, "dataWithCapacity:", 7));
  v8 = 1;
  -[NSMutableData appendBytes:length:](v5, "appendBytes:length:", &v8, 1);
  v7 = bswap32(a3);
  -[NSMutableData appendBytes:length:](v5, "appendBytes:length:", &v7, 4);
  v6 = 0;
  -[NSMutableData appendBytes:length:](v5, "appendBytes:length:", &v6, 2);
  -[DLWAnyTLSSession writeFrame:tag:](self, "writeFrame:tag:", v5, -(__int64)a3);
  objc_release(v5);
}