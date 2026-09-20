// -[DLWAmneziaWGObfuscator deobfsHeaderProtectedBuffer:src:length:] @ 0x1001531b4
signed __int64 __cdecl -[DLWAmneziaWGObfuscator deobfsHeaderProtectedBuffer:src:length:](
        DLWAmneziaWGObfuscator *self,
        SEL a2,
        char *a3,
        const char *a4,
        unsigned __int64 a5)
{
  __n128 v9; // q0
  uint8x8_t v10; // d1
  __int64 v11; // x8
  int8x8_t v12; // d0
  __int64 v13; // x11
  unsigned __int64 v14; // x13
  size_t v16; // x22
  unsigned __int64 v18; // x23
  unsigned __int32 v19; // [xsp+Ch] [xbp-34h] BYREF

  if ( a5 < 0xC )
    return -1;
  v19 = 0;
  v9 = sub_1000040C4(&v19, &v19);
  v11 = 0;
  v9.n128_u32[0] = v19;
  v12 = (int8x8_t)vmovl_u8((uint8x8_t)v9.n128_u64[0]).u64[0];
  while ( 1 )
  {
    v13 = self->msgTypeToJunkSize[v11];
    if ( v13 + 4 > a5 )
      goto LABEL_15;
    v14 = dword_10055FAA8[v11] + v13;
    if ( v11 == 3 )
      break;
    if ( v14 == a5 || self->v3Config.random_trailers && v14 < a5 )
      goto LABEL_10;
LABEL_15:
    if ( ++v11 == 4 )
      return -1;
  }
  if ( v14 > a5 )
    return -1;
LABEL_10:
  v10.i32[0] = *(_DWORD *)&a4[v13];
  v10 = (uint8x8_t)vuzp1_s8(veor_s8(v12, (int8x8_t)*(_OWORD *)&vmovl_u8(v10)), v12);
  if ( v10.i32[0] < self->magicHeaders[v11].min || v10.i32[0] > self->magicHeaders[v11].max )
    goto LABEL_15;
  if ( v11 == 3 )
    v16 = a5 - v13;
  else
    v16 = dword_10055FAA8[v11];
  if ( v11 == 3 )
    v18 = 16;
  else
    v18 = dword_10055FAA8[v11];
  memcpy(a3, &a4[v13], v16);
  if ( v18 > v16 )
    return -1;
  if ( v18 )
    sub_1000040C4(a3, a3);
  return v16;
}
