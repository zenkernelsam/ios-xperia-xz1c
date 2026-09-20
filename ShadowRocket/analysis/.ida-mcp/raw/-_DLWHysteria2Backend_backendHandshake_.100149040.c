// -[DLWHysteria2Backend backendHandshake] @ 0x100149040 size=0x19c
bool __cdecl -[DLWHysteria2Backend backendHandshake](DLWHysteria2Backend *self, SEL a2)
{
  unsigned int v3; // w20
  unsigned int v4; // w0
  NSData *v5; // x20
  size_t v6; // x21
  __int16 v7; // w0
  __int64 v8; // x8
  __int64 v9; // x9
  __int64 v10; // x10
  size_t v11; // x22
  __int64 v12; // x10
  __int64 v13; // x9
  NSMutableData *v14; // x23
  _WORD *v15; // x0
  char *v16; // x24
  char *v17; // x21
  __int64 v18; // x0
  DLWBackendDelegate *v19; // x19

  v3 = -[DLWBackend isDatagram](self, "isDatagram");
  v4 = -[DLWBackend flags](self, "flags");
  if ( v3 )
  {
    -[DLWBackend setFlags:](self, "setFlags:", v4 | 2);
  }
  else if ( (v4 & 1) == 0 )
  {
    -[DLWBackend setFlags:](self, "setFlags:", -[DLWBackend flags](self, "flags") | 1);
    v5 = objc_retainAutoreleasedReturnValue(-[DLWHysteria2Backend addressData](self, "addressData"));
    v6 = -[NSData length](v5, "length");
    v7 = arc4random_uniform(0x1C0u);
    v8 = 3;
    v9 = 4;
    v10 = 10;
    if ( !(v6 >> 30) )
      v10 = 6;
    if ( v6 >= 0x4000 )
      v9 = v10;
    if ( v6 >= 0x40 )
      v8 = v9;
    v11 = (unsigned __int16)(v7 + 64);
    v12 = 4;
    if ( ((v7 + 64) & 0xC000) == 0 )
      v12 = 2;
    if ( ((v7 + 64) & 0xFFC0) != 0 )
      v13 = v12;
    else
      v13 = 1;
    v14 = objc_retainAutoreleasedReturnValue(+[NSMutableData dataWithLength:](&OBJC_CLASS___NSMutableData, "dataWithLength:", v6 + v11 + v13 + v8));
    v15 = -[NSMutableData mutableBytes](objc_retainAutorelease(v14), "mutableBytes");
    *v15 = 260;
    *(_BYTE *)v15 = 68;
    v16 = (char *)v15 + sub_1001491DC(v15 + 1, v6) + 2;
    memcpy(v16, -[NSData bytes](objc_retainAutorelease(v5), "bytes"), v6);
    v17 = &v16[v6];
    v18 = sub_1001491DC(v17, v11);
    arc4random_buf(&v17[v18], v11);
    v19 = objc_retainAutoreleasedReturnValue(-[DLWBackend delegate](self, "delegate"));
    -[DLWBackendDelegate writeProxyWithData:startWriting:](v19, "writeProxyWithData:startWriting:", v14, 1);
    objc_release(v19);
    objc_release(v14);
    objc_release(v5);
  }
  return 1;
}