// _sodium_memzero @ 0x100418708
__int64 __fastcall sodium_memzero(__int64 result, rsize_t a2)
{
  __int64 v2; // x1
  __int64 v3; // x2
  __int64 v4; // x3
  __int64 v5; // x4
  __int64 v6; // x5
  __int64 v7; // x6
  __int64 v8; // x7

  if ( a2 )
  {
    result = memset_s((void *)result, a2, 0, a2);
    if ( (_DWORD)result )
      sodium_misuse(result, v2, v3, v4, v5, v6, v7, v8);
  }
  return result;
}
