// _luaS_init @ 0x100433fa8
int64x2_t __fastcall luaS_init(__int64 a1)
{
  __int64 v2; // x21
  __int64 v3; // x20
  __int64 v4; // x0
  __int64 v5; // x8
  int64x2_t result; // q0
  _QWORD *v7; // x9
  uint64x2_t v8; // q1
  int64x2_t v9; // q2

  v2 = *(_QWORD *)(a1 + 24);
  v3 = 128;
  luaS_resize(a1, 128);
  v4 = luaS_newlstr(a1, "not enough memory", 0x11u);
  *(_QWORD *)(v2 + 240) = v4;
  luaC_fix(a1, v4);
  v5 = *(_QWORD *)(v2 + 240);
  result = (int64x2_t)xmmword_10055FB00;
  v7 = (_QWORD *)(v2 + 520);
  v8 = (uint64x2_t)vdupq_n_s64(0x7Fu);
  v9 = vdupq_n_s64(2u);
  do
  {
    if ( (vmovn_s64((int64x2_t)vcgtq_u64(v8, (uint64x2_t)result)).u8[0] & 1) != 0 )
      *(v7 - 1) = v5;
    if ( (vmovn_s64((int64x2_t)vcgtq_u64((uint64x2_t)vdupq_n_s64(0x7Fu), (uint64x2_t)result)).i32[1] & 1) != 0 )
      *v7 = v5;
    result = vaddq_s64(result, v9);
    v7 += 2;
    v3 -= 2;
  }
  while ( v3 );
  return result;
}
