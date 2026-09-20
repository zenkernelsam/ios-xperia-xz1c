// _onig_snprintf_with_pattern @ 0x1003ddeac
__int64 __fastcall onig_snprintf_with_pattern(
        char *a1,
        int a2,
        __int64 a3,
        unsigned __int8 *a4,
        unsigned __int64 a5,
        char *__format,
        int a7,
        int a8,
        char a9)
{
  __int64 result; // x0
  char *v15; // x25
  unsigned int v16; // w8
  char v17; // t1
  int v18; // w24
  unsigned int v19; // w8
  char v20; // t1
  int v21; // t1
  __int64 v22; // x8
  char *v23; // x9
  char v24; // t1
  char *v26; // x8
  __int64 v27; // x9
  char v28; // t1
  int v29; // t1
  __int64 v30; // x8
  char *v31; // x9
  char v32; // t1
  char __str[6]; // [xsp+1Ah] [xbp-46h] BYREF

  result = vsnprintf(a1, a2, __format, &a9);
  if ( (int)result + 4 * ((int)a5 - (int)a4) + 4 < a2 )
  {
    *(_DWORD *)&a1[strlen(a1)] = 3088442;
    result = onigenc_str_bytelen_null((__int64)&OnigEncodingASCII, a1);
    v15 = &a1[(int)result];
    while ( (unsigned __int64)a4 < a5 )
    {
      if ( (*(unsigned int (__fastcall **)(unsigned __int8 *))a3)(a4) != 1 )
      {
        result = (*(__int64 (__fastcall **)(unsigned __int8 *))a3)(a4);
        v18 = result;
        if ( *(_DWORD *)(a3 + 20) == 1 )
        {
          if ( (int)result >= 1 )
          {
            v19 = result + 1;
            do
            {
              v20 = *a4++;
              *v15++ = v20;
              --v19;
            }
            while ( v19 > 1 );
          }
        }
        else if ( (int)result >= 1 )
        {
          do
          {
            v21 = *a4++;
            snprintf(__str, 5u, "\\x%02x", v21);
            result = onigenc_str_bytelen_null((__int64)&OnigEncodingASCII, __str);
            if ( (int)result >= 1 )
            {
              v22 = (unsigned int)result;
              v23 = __str;
              do
              {
                v24 = *v23++;
                *v15++ = v24;
                --v22;
              }
              while ( v22 );
            }
          }
          while ( v18-- > 1 );
        }
        continue;
      }
      result = *a4;
      if ( (_DWORD)result == 47 )
      {
        *v15 = 92;
        v26 = v15 + 1;
        v27 = 2;
      }
      else
      {
        if ( (_DWORD)result == 92 )
        {
          ++a4;
          *v15++ = 92;
          result = (*(__int64 (__fastcall **)(unsigned __int8 *))a3)(a4);
          if ( (int)result >= 1 )
          {
            v16 = result + 1;
            do
            {
              v17 = *a4++;
              *v15++ = v17;
              --v16;
            }
            while ( v16 > 1 );
          }
          continue;
        }
        result = (*(__int64 (__fastcall **)(__int64, __int64))(a3 + 88))(result, 7);
        if ( !(_DWORD)result )
        {
          result = (*(__int64 (__fastcall **)(_QWORD, __int64))(a3 + 88))(*a4, 9);
          if ( !(_DWORD)result )
          {
            v29 = *a4++;
            snprintf(__str, 5u, "\\x%02x", v29);
            result = onigenc_str_bytelen_null((__int64)&OnigEncodingASCII, __str);
            if ( (int)result >= 1 )
            {
              v30 = (unsigned int)result;
              v31 = __str;
              do
              {
                v32 = *v31++;
                *v15++ = v32;
                --v30;
              }
              while ( v30 );
            }
            continue;
          }
        }
        v27 = 1;
        v26 = v15;
      }
      v28 = *a4++;
      v15 += v27;
      *v26 = v28;
    }
    *(_WORD *)v15 = 47;
  }
  return result;
}
