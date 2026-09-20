// -[DLWKcpXTeaBlockCrypt initWithPassword:keySize:] @ 0x1003f2cfc
DLWKcpXTeaBlockCrypt *__cdecl -[DLWKcpXTeaBlockCrypt initWithPassword:keySize:](
        DLWKcpXTeaBlockCrypt *self,
        SEL a2,
        id a3,
        signed __int64 a4)
{
  DLWKcpXTeaBlockCrypt *v4; // x0
  DLWKcpXTeaBlockCrypt *v5; // x19
  NSData *v6; // x20
  _QWORD *v7; // x21
  unsigned int v8; // w8
  uint16x4_t v9; // d0
  uint16x4_t v10; // d2
  uint16x4_t v11; // d3
  uint16x4_t v12; // d4
  int8x16_t v13; // q1
  int8x16_t v14; // q2
  unsigned int *v15; // x9
  unsigned __int64 v16; // x10
  unsigned int v17; // w12
  unsigned int v18; // w13
  objc_super v20; // [xsp+0h] [xbp-50h] BYREF
  int8x16_t v21; // [xsp+10h] [xbp-40h] BYREF

  v20.receiver = self;
  v20.super_class = (Class)&OBJC_CLASS___DLWKcpXTeaBlockCrypt;
  v4 = -[DLWKcpBlockCrypt initWithPassword:keySize:](&v20, "initWithPassword:keySize:", a3, a4);
  v5 = v4;
  if ( v4 )
  {
    -[DLWKcpBlockCrypt setBlockSize:](v4, "setBlockSize:", 8);
    v6 = objc_retainAutoreleasedReturnValue(-[DLWKcpBlockCrypt derivedKey](v5, "derivedKey"));
    v7 = -[NSData bytes](objc_retainAutorelease(v6), "bytes");
    objc_release(v6);
    v8 = 0;
    v9.i16[0] = (unsigned __int8)*(_OWORD *)v7;
    v9.i16[1] = (unsigned __int8)BYTE4(*v7);
    v9.i16[2] = (unsigned __int8)v7[1];
    v9.i16[3] = (unsigned __int8)BYTE12(*(_OWORD *)v7);
    v10.i16[0] = (unsigned __int8)BYTE1(*(_OWORD *)v7);
    v10.i16[1] = (unsigned __int8)((unsigned __int16)WORD2(*v7) >> 8);
    v10.i16[2] = (unsigned __int8)BYTE1(v7[1]);
    v10.i16[3] = (unsigned __int8)((unsigned __int16)WORD6(*(_OWORD *)v7) >> 8);
    v11.i16[0] = (unsigned __int8)BYTE2(*(_OWORD *)v7);
    v11.i16[1] = (unsigned __int8)BYTE6(*v7);
    v11.i16[2] = (unsigned __int8)BYTE2(v7[1]);
    v11.i16[3] = (unsigned __int8)BYTE14(*(_OWORD *)v7);
    v12.i16[0] = BYTE3(*(_OWORD *)v7);
    v12.i16[1] = (unsigned __int8)HIBYTE(*v7);
    v12.i16[2] = BYTE3(v7[1]);
    v12.i16[3] = (unsigned __int8)HIBYTE(*(_OWORD *)v7);
    v13 = (int8x16_t)vmovl_u16(v10);
    v14.i64[0] = 0xFF000000FFLL;
    v14.i64[1] = 0xFF000000FFLL;
    v21 = vorrq_s8(
            vorrq_s8(
              (int8x16_t)vshlq_n_s32((int32x4_t)vandq_s8(v13, v14), 0x10u),
              (int8x16_t)vshlq_n_s32((int32x4_t)vmovl_u16(v9), 0x18u)),
            vorrq_s8(
              (int8x16_t)vshlq_n_s32((int32x4_t)vandq_s8((int8x16_t)vmovl_u16(v11), v14), 8u),
              vandq_s8((int8x16_t)vmovl_u16(v12), v14)));
    v15 = &v5->table[1];
    v16 = -2;
    do
    {
      v17 = v8 + *(_DWORD *)((unsigned __int64)&v21 | (4LL * (v8 & 3)));
      v8 -= 1640531527;
      v18 = v8 + *(_DWORD *)((unsigned __int64)&v21 | (4LL * ((v8 >> 11) & 3)));
      *(v15 - 1) = v17;
      *v15 = v18;
      v16 += 2LL;
      v15 += 2;
    }
    while ( v16 < 0x3E );
  }
  return v5;
}
