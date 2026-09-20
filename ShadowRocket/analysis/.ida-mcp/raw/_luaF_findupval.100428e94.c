// _luaF_findupval @ 0x100428e94
__int64 __fastcall luaF_findupval(_QWORD *a1, unsigned __int64 a2)
{
  unsigned __int64 *v4; // x8
  __int64 *v5; // x21
  unsigned __int64 v6; // x9
  __int64 result; // x0
  __int64 v8; // x8

  v5 = a1 + 8;
  v4 = (unsigned __int64 *)a1[8];
  if ( v4 && (v6 = *v4, *v4 >= a2) )
  {
    while ( 1 )
    {
      result = (__int64)v4;
      if ( v6 == a2 )
        break;
      v4 = (unsigned __int64 *)v4[2];
      if ( v4 )
      {
        v6 = *v4;
        if ( *v4 >= a2 )
          continue;
      }
      v5 = (__int64 *)(result + 16);
      goto LABEL_7;
    }
  }
  else
  {
LABEL_7:
    result = luaM_realloc_(a1, 0, 0, 32);
    *(_QWORD *)(result + 16) = *v5;
    *(_DWORD *)(result + 24) = 1;
    *v5 = result;
    *(_QWORD *)result = a2;
    *(_QWORD *)(result + 8) = 0;
    if ( (_QWORD *)a1[10] == a1 )
    {
      v8 = a1[3];
      a1[10] = *(_QWORD *)(v8 + 168);
      *(_QWORD *)(v8 + 168) = a1;
    }
  }
  return result;
}
