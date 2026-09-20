// _ngtcp2_dcidtr_verify_token_uniqueness @ 0x100486d14
__int64 __fastcall ngtcp2_dcidtr_verify_token_uniqueness(__int64 a1)
{
  __int64 result; // x0

  result = sub_100486D84(a1 + 1648);
  if ( !(_DWORD)result )
    return sub_100486D84(a1);
  return result;
}
