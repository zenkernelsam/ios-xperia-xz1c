// -[DLWSocksBackend socksChapHmacMD5] @ 0x10018dac4 size=0x250
void __cdecl -[DLWSocksBackend socksChapHmacMD5](DLWSocksBackend *self, SEL a2)
{
  DLWServer *v3; // x20
  NSString *v4; // x21
  const char *v5; // x22
  int v6; // w23
  NSMutableData *v7; // x20
  _DWORD *v8; // x21
  __int64 v9; // x8
  int8x16_t v10; // q0
  int8x16_t v11; // q1
  DLWBackendDelegate *v12; // x19
  _BYTE v13[16]; // [xsp+4h] [xbp-14Ch] BYREF
  _BYTE v14[92]; // [xsp+14h] [xbp-13Ch] BYREF
  _OWORD v15[4]; // [xsp+70h] [xbp-E0h] BYREF
  char v16; // [xsp+B0h] [xbp-A0h]
  _BYTE v17[72]; // [xsp+C0h] [xbp-90h] BYREF

  v3 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
  v4 = objc_retainAutoreleasedReturnValue(-[DLWServer password](v3, "password"));
  v5 = -[NSString UTF8String](objc_retainAutorelease(v4), "UTF8String");
  objc_release(v4);
  objc_release(v3);
  v6 = strlen(v5);
  v7 = objc_retainAutoreleasedReturnValue(+[NSMutableData dataWithLength:](&OBJC_CLASS___NSMutableData, "dataWithLength:", 20));
  v8 = -[NSMutableData mutableBytes](objc_retainAutorelease(v7), "mutableBytes");
  *v8 = 268697857;
  if ( v6 >= 65 )
  {
    sub_1002D85C8(v14);
    sub_1002D9E00(v14, v5, v6 & 0x7FFFFFFF);
    v5 = v13;
    sub_1002D9E50(v13, v14);
    v6 = 16;
  }
  memset(v17, 0, 65);
  memset(v15, 0, sizeof(v15));
  v16 = 0;
  __memcpy_chk(v17, v5, v6, 65);
  __memcpy_chk(v15, v5, v6, 65);
  v9 = 0;
  v10.i64[0] = 0x3636363636363636LL;
  v10.i64[1] = 0x3636363636363636LL;
  v11.i64[0] = 0x5C5C5C5C5C5C5C5CLL;
  v11.i64[1] = 0x5C5C5C5C5C5C5C5CLL;
  do
  {
    *(int8x16_t *)&v17[v9 * 16] = veorq_s8(*(int8x16_t *)&v17[v9 * 16], v10);
    v15[v9] = veorq_s8((int8x16_t)v15[v9], v11);
    ++v9;
  }
  while ( v9 != 4 );
  sub_1002D85C8(v14);
  sub_1002D9E00(v14, v17, 64);
  sub_1002D9E00(v14, self->chap->var4, self->chap->var2);
  sub_1002D9E50(v17, v14);
  free(self->chap->var4);
  self->chap->var4 = 0;
  sub_1002D85C8(v14);
  sub_1002D9E00(v14, v15, 64);
  sub_1002D9E00(v14, v17, 16);
  sub_1002D9E50(v8 + 1, v14);
  v12 = objc_retainAutoreleasedReturnValue(-[DLWBackend delegate](self, "delegate"));
  -[DLWBackendDelegate writeProxyWithData:startWriting:](v12, "writeProxyWithData:startWriting:", v7, 0);
  objc_release(v12);
  objc_release(v7);
}