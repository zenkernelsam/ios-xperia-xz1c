// _argon2_fill_memory_blocks @ 0x10040df0c
__int64 __fastcall argon2_fill_memory_blocks(__int64 result, int a2)
{
  __int64 v2; // x20
  __int64 v3; // x19
  __int64 v4; // x22
  unsigned __int64 v5; // x8
  __int64 v6; // x25
  unsigned __int64 v7; // x26
  __int64 v8; // x21

  if ( result )
  {
    v3 = result;
    if ( *(_DWORD *)(result + 36) )
    {
      v4 = 0;
      LODWORD(v5) = 1;
      LODWORD(v6) = a2;
      do
      {
        LODWORD(v2) = v2 & 0xFFFFFF00 | v4;
        if ( (_DWORD)v5 )
        {
          v7 = 0;
          v2 = (unsigned int)v2 & 0xFFFFFF03;
          v8 = (unsigned int)v6;
          v6 |= 0xFFFFFFFF00000000LL;
          do
          {
            result = argon2_fill_segment_ref(v3, v8, v2);
            ++v7;
            v5 = *(unsigned int *)(v3 + 36);
            v6 += (__int64)&_mh_execute_header;
            v8 += (__int64)&_mh_execute_header;
          }
          while ( v7 < v5 );
        }
        ++v4;
      }
      while ( v4 != 4 );
    }
  }
  return result;
}
