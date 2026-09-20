// _masque_capsule_encode @ 0x100447de8
__int64 __fastcall masque_capsule_encode(__int64 a1, size_t a2, __int64 a3, const void *a4, size_t a5)
{
  __int64 v10; // x24
  __int64 v12; // x25
  __int64 v13; // x0
  __int64 v14; // x23

  if ( !a1 || !a4 && a5 )
    return 0;
  v12 = masque_varint_len(a3);
  v13 = masque_varint_len(a5);
  v10 = 0;
  if ( v12 && v13 )
  {
    if ( v12 + a5 + v13 > a2 )
      return 0;
    v14 = masque_varint_encode(a1, a2, a3);
    v10 = masque_varint_encode(a1 + v14, a2 - v14, a5) + v14;
    if ( a5 )
    {
      memcpy((void *)(a1 + v10), a4, a5);
      v10 += a5;
    }
  }
  return v10;
}
