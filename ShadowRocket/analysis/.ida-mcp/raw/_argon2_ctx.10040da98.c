// _argon2_ctx @ 0x10040da98
__int64 __fastcall argon2_ctx(__int64 a1, int a2)
{
  __int64 result; // x0
  unsigned int v5; // w8
  unsigned int v6; // w8
  __int64 v7; // x20
  _QWORD v8[2]; // [xsp+8h] [xbp-48h] BYREF
  unsigned int v9; // [xsp+18h] [xbp-38h]
  int v10; // [xsp+1Ch] [xbp-34h]
  int v11; // [xsp+20h] [xbp-30h]
  unsigned int v12; // [xsp+24h] [xbp-2Ch]
  int v13; // [xsp+28h] [xbp-28h]
  __int64 v14; // [xsp+2Ch] [xbp-24h]
  int v15; // [xsp+34h] [xbp-1Ch]

  result = argon2_validate_inputs();
  if ( !(_DWORD)result )
  {
    if ( (unsigned int)(a2 - 3) >= 0xFFFFFFFE )
    {
      v8[0] = 0;
      v5 = *(_DWORD *)(a1 + 80);
      v9 = *(_DWORD *)(a1 + 76);
      v10 = -1;
      v14 = *(_QWORD *)(a1 + 84);
      if ( v5 <= 8 * (int)v14 )
        v5 = 8 * v14;
      v6 = v5 / (4 * (int)v14);
      v11 = v6 * 4 * v14;
      v12 = v6;
      v13 = 4 * v6;
      v15 = a2;
      result = argon2_initialize(v8, a1);
      if ( !(_DWORD)result )
      {
        if ( v9 )
        {
          v7 = 0;
          do
          {
            argon2_fill_memory_blocks(v8, v7);
            v7 = (unsigned int)(v7 + 1);
          }
          while ( (unsigned int)v7 < v9 );
        }
        argon2_finalize(a1, v8);
        return 0;
      }
    }
    else
    {
      return 4294967270LL;
    }
  }
  return result;
}
