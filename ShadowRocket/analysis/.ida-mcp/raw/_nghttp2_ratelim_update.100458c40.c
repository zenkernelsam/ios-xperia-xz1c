// _nghttp2_ratelim_update @ 0x100458c40
unsigned __int64 *__fastcall nghttp2_ratelim_update(unsigned __int64 *result, unsigned __int64 a2)
{
  unsigned __int64 v2; // x8
  bool v3; // cf
  unsigned __int64 v4; // x8
  unsigned __int64 v5; // x9
  unsigned __int64 v6; // x8
  unsigned __int64 v7; // x9
  unsigned __int64 v8; // x8

  v2 = result[3];
  v3 = a2 >= v2;
  v4 = a2 - v2;
  if ( v4 )
  {
    if ( v4 == 0 || !v3 )
      v4 = 1;
    result[3] = a2;
    v5 = result[1];
    if ( !is_mul_ok(v4, v5) || (v6 = v5 * v4, v7 = result[2], __CFADD__(v6, v7)) )
    {
      v8 = *result;
    }
    else
    {
      v8 = v7 + v6;
      if ( v8 >= *result )
        v8 = *result;
    }
    result[2] = v8;
  }
  return result;
}
