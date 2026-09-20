// -[GCDAsyncSocket flushSSLBuffers] @ 0x10021bf3c
void __cdecl -[GCDAsyncSocket flushSSLBuffers](GCDAsyncSocket *self, SEL a2)
{
  _QWORD *v3; // x20
  char *v4; // x21
  unsigned int v5; // w22
  signed __int64 v6; // x3
  size_t v7; // x22
  signed __int64 v8; // x23
  char *v9; // x0
  signed __int64 v10; // x0
  GCDAsyncSocketPreBuffer *sslPreBuffer; // x0
  signed __int64 v12; // [xsp+8h] [xbp-88h] BYREF
  _QWORD v13[6]; // [xsp+10h] [xbp-80h] BYREF
  __int64 v14; // [xsp+40h] [xbp-50h] BYREF
  __int64 *v15; // [xsp+48h] [xbp-48h]
  __int64 v16; // [xsp+50h] [xbp-40h]
  __int64 v17; // [xsp+58h] [xbp-38h]

  if ( !-[GCDAsyncSocketPreBuffer availableBytes](self->preBuffer, "availableBytes") )
  {
    v14 = 0;
    v15 = &v14;
    v16 = 0x2020000000LL;
    v17 = 0;
    v13[0] = _NSConcreteStackBlock;
    v13[1] = 3254779904LL;
    v13[2] = sub_10021C148;
    v13[3] = &unk_100718970;
    v13[4] = self;
    v13[5] = &v14;
    v3 = objc_retainBlock(v13);
    ((void (*)(void))v3[2])();
    while ( v15[3] )
    {
      -[GCDAsyncSocketPreBuffer ensureCapacityForWrite:](self->preBuffer, "ensureCapacityForWrite:");
      v4 = -[GCDAsyncSocketPreBuffer writeBuffer](self->preBuffer, "writeBuffer");
      v12 = 0;
      v5 = -[GCDAsyncSocket ssl_read:length:processed:](self, "ssl_read:length:processed:", v4, v15[3], &v12);
      v6 = v12;
      if ( (self->config & 0x40) != 0 && v12 )
      {
        v12 = -[GCDXTLSParser readBytes:length:](self->xtlsParser, "readBytes:length:", v4, v12);
        if ( -[GCDXTLSParser isDirectIn](self->xtlsParser, "isDirectIn") )
        {
          v7 = -[GCDAsyncSocketPreBuffer availableBytes](self->sslPreBuffer, "availableBytes");
          if ( v7 )
          {
            v8 = v12;
            if ( v8 + v7 > -[GCDAsyncSocketPreBuffer availableSpace](self->preBuffer, "availableSpace") )
            {
              -[GCDAsyncSocketPreBuffer ensureCapacityForWrite:](self->preBuffer, "ensureCapacityForWrite:", v12 + v7);
              v4 = -[GCDAsyncSocketPreBuffer writeBuffer](self->preBuffer, "writeBuffer");
            }
            v9 = -[GCDAsyncSocketPreBuffer readBuffer](self->sslPreBuffer, "readBuffer");
            memcpy(&v4[v12], v9, v7);
            v10 = -[GCDXTLSParser readBytes:length:](self->xtlsParser, "readBytes:length:", &v4[v12], v7);
            v12 += v10;
            -[GCDAsyncSocketPreBuffer didRead:](self->sslPreBuffer, "didRead:", v10);
          }
          sslPreBuffer = self->sslPreBuffer;
          self->sslPreBuffer = 0;
          objc_release(sslPreBuffer);
          v5 = -9849;
        }
        v6 = v12;
      }
      if ( v6 )
        -[GCDAsyncSocketPreBuffer didWrite:](self->preBuffer, "didWrite:", v6);
      if ( v5 )
        break;
      ((void (__fastcall *)(_QWORD *))v3[2])(v3);
    }
    objc_release(v3);
    _Block_object_dispose(&v14, 8);
  }
}
