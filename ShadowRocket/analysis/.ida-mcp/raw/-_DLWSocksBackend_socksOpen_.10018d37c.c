// -[DLWSocksBackend socksOpen] @ 0x10018d37c size=0x494
void __cdecl -[DLWSocksBackend socksOpen](DLWSocksBackend *self, SEL a2)
{
  DLWServer *v3; // x20
  NSString *v4; // x21
  DLWServer *v5; // x22
  NSString *v6; // x23
  _BOOL4 v7; // w24
  DLWServer *v8; // x21
  NSString *v9; // x20
  uint32_t v10; // w23
  size_t v11; // x21
  _BYTE *v12; // x0
  _BYTE *v13; // x22
  __int64 v14; // x10
  uint64x2_t v15; // q0
  _BYTE *v16; // x11
  __int64 v17; // x12
  char v18; // w17
  int8x16_t v19; // q17
  int16x4_t v20; // d18
  int16x4_t v21; // d18
  int16x4_t v22; // d18
  int16x4_t v23; // d18
  unsigned __int64 v24; // x24
  uint32_t v25; // w23
  uint32_t v26; // w0
  char v27; // w9
  NSData *v29; // x0
  const char *v30; // x2
  __int64 v31; // x3
  NSData *v32; // x21
  DLWBackendDelegate *v33; // x19

  v3 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
  v4 = objc_retainAutoreleasedReturnValue(-[DLWServer user](v3, "user"));
  if ( -[NSString length](v4, "length") )
  {
    v5 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
    v6 = objc_retainAutoreleasedReturnValue(-[DLWServer password](v5, "password"));
    v7 = -[NSString length](v6, "length") == 0;
    objc_release(v6);
    objc_release(v5);
  }
  else
  {
    v7 = 1;
  }
  objc_release(v4);
  objc_release(v3);
  v8 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
  v9 = objc_retainAutoreleasedReturnValue(-[DLWServer method](v8, "method"));
  objc_release(v8);
  if ( -[NSString isEqualToString:](v9, "isEqualToString:", CFSTR("random")) )
  {
    v10 = arc4random_uniform(0xF8u);
    v11 = v10 + 5;
    v12 = malloc(v11);
    v13 = v12;
    *v12 = 5;
    v12[1] = v10 + 3;
    if ( (unsigned int)v11 >= 3 )
    {
      v14 = (v11 + 13) & 0x1FFFFFFF0LL;
      v15 = (uint64x2_t)vdupq_n_s64(v11 - 3);
      v16 = v12 + 8;
      v17 = 17;
      do
      {
        v18 = v17 - 17;
        v19 = (int8x16_t)vdupq_n_s64(v17 - 17);
        v20 = (int16x4_t)vmovn_s64((int64x2_t)vcgeq_u64(v15, (uint64x2_t)vorrq_s8(v19, (int8x16_t)xmmword_10055FB00)));
        if ( (vuzp1_s8((int8x8_t)vuzp1_s16(v20, *(int16x4_t *)v15.i8), *(int8x8_t *)v15.i8).u8[0] & 1) != 0 )
          *(v16 - 6) = v18;
        if ( (vuzp1_s8((int8x8_t)vuzp1_s16(v20, *(int16x4_t *)v15.i8), *(int8x8_t *)v15.i8).i8[1] & 1) != 0 )
          *(v16 - 5) = v18 | 1;
        if ( (vuzp1_s8(
                (int8x8_t)vuzp1_s16(
                            *(int16x4_t *)v15.i8,
                            (int16x4_t)vmovn_s64((int64x2_t)vcgeq_u64(
                                                              v15,
                                                              (uint64x2_t)vorrq_s8(v19, (int8x16_t)xmmword_10055FAF0)))),
                *(int8x8_t *)v15.i8).i8[2]
            & 1) != 0 )
        {
          *(v16 - 4) = v18 | 2;
          *(v16 - 3) = v18 | 3;
        }
        v21 = (int16x4_t)vmovn_s64((int64x2_t)vcgeq_u64(v15, (uint64x2_t)vorrq_s8(v19, (int8x16_t)xmmword_10055FAE0)));
        if ( (vuzp1_s8(*(int8x8_t *)v15.i8, (int8x8_t)vuzp1_s16(v21, *(int16x4_t *)v15.i8)).i32[1] & 1) != 0 )
          *(v16 - 2) = v18 | 4;
        if ( (vuzp1_s8(*(int8x8_t *)v15.i8, (int8x8_t)vuzp1_s16(v21, *(int16x4_t *)v15.i8)).i8[5] & 1) != 0 )
          *(v16 - 1) = v18 | 5;
        if ( (vuzp1_s8(
                *(int8x8_t *)v15.i8,
                (int8x8_t)vuzp1_s16(
                            *(int16x4_t *)v15.i8,
                            (int16x4_t)vmovn_s64((int64x2_t)vcgeq_u64(
                                                              v15,
                                                              (uint64x2_t)vorrq_s8(v19, (int8x16_t)xmmword_10055FAD0))))).i8[6]
            & 1) != 0 )
        {
          *v16 = v18 | 6;
          v16[1] = v18 | 7;
        }
        v22 = (int16x4_t)vmovn_s64((int64x2_t)vcgeq_u64(v15, (uint64x2_t)vorrq_s8(v19, (int8x16_t)xmmword_10055FE10)));
        if ( (vuzp1_s8((int8x8_t)vuzp1_s16(v22, *(int16x4_t *)v15.i8), *(int8x8_t *)v15.i8).u8[0] & 1) != 0 )
          v16[2] = v18 | 8;
        if ( (vuzp1_s8((int8x8_t)vuzp1_s16(v22, *(int16x4_t *)v15.i8), *(int8x8_t *)v15.i8).i8[1] & 1) != 0 )
          v16[3] = v18 | 9;
        if ( (vuzp1_s8(
                (int8x8_t)vuzp1_s16(
                            *(int16x4_t *)v15.i8,
                            (int16x4_t)vmovn_s64((int64x2_t)vcgeq_u64(
                                                              v15,
                                                              (uint64x2_t)vorrq_s8(v19, (int8x16_t)xmmword_10055FE00)))),
                *(int8x8_t *)v15.i8).i8[2]
            & 1) != 0 )
        {
          v16[4] = v18 | 0xA;
          v16[5] = v18 | 0xB;
        }
        v23 = (int16x4_t)vmovn_s64((int64x2_t)vcgeq_u64(v15, (uint64x2_t)vorrq_s8(v19, (int8x16_t)xmmword_10055FDF0)));
        if ( (vuzp1_s8(*(int8x8_t *)v15.i8, (int8x8_t)vuzp1_s16(v23, *(int16x4_t *)v15.i8)).i32[1] & 1) != 0 )
          v16[6] = v18 | 0xC;
        if ( (vuzp1_s8(*(int8x8_t *)v15.i8, (int8x8_t)vuzp1_s16(v23, *(int16x4_t *)v15.i8)).i8[5] & 1) != 0 )
          v16[7] = v18 | 0xD;
        if ( (vuzp1_s8(
                *(int8x8_t *)v15.i8,
                (int8x8_t)vuzp1_s16(
                            *(int16x4_t *)v15.i8,
                            (int16x4_t)vmovn_s64((int64x2_t)vcgeq_u64(
                                                              v15,
                                                              (uint64x2_t)vorrq_s8(v19, (int8x16_t)xmmword_10055FDE0))))).i8[6]
            & 1) != 0 )
        {
          v16[8] = v18 | 0xE;
          v16[9] = v18 | 0xF;
        }
        v17 += 16;
        v16 += 16;
        v14 -= 16;
      }
      while ( v14 );
    }
    if ( v7 )
      v12[3] = v10 + 3;
    v24 = v10 + 4;
    if ( (int)v24 >= 3 )
    {
      v25 = v10 + 3;
      do
      {
        v26 = arc4random_uniform(v25);
        v27 = v13[v24];
        v13[v24] = v13[v26 + 2];
        v13[v26 + 2] = v27;
        --v25;
      }
      while ( v24-- > 3 );
    }
    v29 = objc_retainAutoreleasedReturnValue(
            +[NSData dataWithBytesNoCopy:length:freeWhenDone:](
              &OBJC_CLASS___NSData,
              "dataWithBytesNoCopy:length:freeWhenDone:",
              v13,
              v11,
              1));
  }
  else
  {
    if ( -[NSString isEqualToString:](v9, "isEqualToString:", CFSTR("strict")) )
    {
      if ( v7 )
        v30 = (const char *)&unk_10055F11C;
      else
        v30 = "\x05\x01\x02";
      v31 = 3;
    }
    else
    {
      v30 = (const char *)&unk_10055FE5E;
      v31 = 4;
    }
    v29 = objc_retainAutoreleasedReturnValue(+[NSData dataWithBytes:length:](&OBJC_CLASS___NSData, "dataWithBytes:length:", v30, v31));
  }
  v32 = v29;
  -[DLWBackend setFlags:](self, "setFlags:", -[DLWBackend flags](self, "flags") | 2);
  v33 = objc_retainAutoreleasedReturnValue(-[DLWBackend delegate](self, "delegate"));
  -[DLWBackendDelegate writeProxyWithData:startWriting:](v33, "writeProxyWithData:startWriting:", v32, 0);
  objc_release(v33);
  objc_release(v9);
  objc_release(v32);
}