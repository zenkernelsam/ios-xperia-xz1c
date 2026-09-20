// _endpoint_age_out @ 0x10039d75c
__int64 __fastcall endpoint_age_out(__int64 result, unsigned __int64 a2, unsigned __int64 a3)
{
  __int64 v3; // x8
  __int64 v4; // x9
  int v5; // w10
  unsigned __int64 v6; // x10
  bool v7; // cf
  unsigned __int64 v8; // x10
  __int64 v9; // x10
  unsigned __int64 v10; // x11
  unsigned __int64 v11; // x10
  unsigned int v13; // w8

  if ( result )
  {
    v3 = *(unsigned int *)(result + 3944);
    if ( (int)v3 >= 1 )
    {
      v4 = result + 217;
      do
      {
        if ( *(_BYTE *)(v4 - 1) == 1 )
        {
          v5 = *(_DWORD *)(v4 - 113);
          if ( v5 != 3 )
          {
            if ( v5 == 4 && *(_QWORD *)(v4 - 41) <= a2 )
              goto LABEL_12;
            v6 = *(_QWORD *)(v4 - 25);
            if ( !v6 )
            {
              v9 = *(_QWORD *)(v4 - 33);
              v10 = v9 - 1;
              v11 = a2 - v9;
              if ( v10 < a2 && v11 > a3 )
                *(_BYTE *)(v4 - 1) = 0;
              goto LABEL_19;
            }
            v7 = a2 >= v6;
            v8 = a2 - v6;
            if ( v7 && v8 > a3 )
LABEL_12:
              *(_WORD *)(v4 - 1) = 0;
          }
        }
LABEL_19:
        v4 += 120;
        --v3;
      }
      while ( v3 );
    }
    v13 = *(_DWORD *)(result + 3948);
    if ( (v13 & 0x80000000) == 0 && (*(_BYTE *)(result + 120LL * v13 + 216) & 1) == 0 )
      return endpoint_select_best(result);
  }
  return result;
}
