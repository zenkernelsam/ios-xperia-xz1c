// _onig_st_foreach @ 0x1003ef3f8
__int64 __fastcall onig_st_foreach(__int64 a1, __int64 (__fastcall *a2)(_QWORD, _QWORD, __int64), __int64 a3)
{
  int v3; // w8
  __int64 v7; // x23
  _QWORD *v8; // x22
  _QWORD *v9; // x24
  int v10; // w0
  _QWORD *v11; // x8
  _QWORD *v12; // x25
  _QWORD *v13; // x8

  v3 = *(_DWORD *)(a1 + 8);
  if ( v3 >= 1 )
  {
    v7 = 0;
    while ( 1 )
    {
      v8 = *(_QWORD **)(*(_QWORD *)(a1 + 16) + 8 * v7);
      if ( v8 )
        break;
LABEL_24:
      if ( ++v7 >= v3 )
        return 0;
    }
    v9 = 0;
    while ( 1 )
    {
      v10 = a2(v8[1], v8[2], a3);
      if ( v10 <= 1 )
      {
        if ( v10 )
        {
          v12 = v8;
          if ( v10 == 1 )
            return 0;
          goto LABEL_22;
        }
      }
      else
      {
        if ( v10 == 2 )
        {
          if ( v9 )
            v13 = v9 + 3;
          else
            v13 = (_QWORD *)(*(_QWORD *)(a1 + 16) + 8 * v7);
          v12 = (_QWORD *)v8[3];
          *v13 = v12;
          free(v8);
          --*(_DWORD *)(a1 + 12);
          goto LABEL_22;
        }
        if ( v10 != 3 )
        {
          v12 = v8;
          goto LABEL_22;
        }
        if ( v7 >= *(int *)(a1 + 8) )
          return 1;
        v11 = *(_QWORD **)(*(_QWORD *)(a1 + 16) + 8 * v7);
        if ( !v11 )
          return 1;
        while ( v11 != v8 )
        {
          v11 = (_QWORD *)v11[3];
          if ( !v11 )
            return 1;
        }
      }
      v12 = (_QWORD *)v8[3];
      v9 = v8;
LABEL_22:
      v8 = v12;
      if ( !v12 )
      {
        v3 = *(_DWORD *)(a1 + 8);
        goto LABEL_24;
      }
    }
  }
  return 0;
}
